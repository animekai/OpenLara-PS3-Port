#include <string.h>
#include <cstdio>
#include <malloc.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <io/pad.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <SDL2/SDL.h>
#include "ps3_log.h"
#include "ps3_menu.h"
#define _OS_PS3 1
#define _GAPI_SW 1
#define INV_QUALITY
#define INV_STEREO
#include "game.h"
#define WIN_W 1280
#define WIN_H 720
#define RENDER_W 960   // buffer SW (upscale x4/3 en gcmPresent)
#define RENDER_H 540
unsigned int startTime;
int osGetTimeMS() { static uint64 base = 0; uint64 tb = __builtin_ppc_get_timebase(); if (!base) base = tb; return int((tb - base) / 79800ULL) + 1; }
bool osJoyReady(int index) { return index == 0; }
void osJoyVibrate(int index, float L, float R) { (void)index; (void)L; (void)R; }
gcmContextData *gcmCtx = NULL; uint32_t *gcmBuf[2]; uint32_t gcmOff[2]; int gcmCur = 0;
#define RSX_CB_SIZE   (1024 * 1024)
#define RSX_HOST_SIZE (32 * 1024 * 1024)

void gcmInitVideo() {
    void *host = memalign(1024*1024, RSX_HOST_SIZE);
    rsxInit(&gcmCtx, RSX_CB_SIZE, RSX_HOST_SIZE, host);
    videoConfiguration vc; memset(&vc, 0, sizeof(vc)); vc.resolution = VIDEO_RESOLUTION_720; vc.format = VIDEO_BUFFER_FORMAT_XRGB; vc.pitch = WIN_W * 4;
    videoConfigure(0, &vc, NULL, 0);
    for (int i = 0; i < 100; i++) {
        videoState vs;
        if (videoGetState(0, 0, &vs) == 0 && vs.state == VIDEO_STATE_ENABLED) break;
        usleep(10000);
    }
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (int i = 0; i < 2; i++) { gcmBuf[i] = (uint32_t*)rsxMemalign(64, WIN_W*WIN_H*4); rsxAddressToOffset(gcmBuf[i], &gcmOff[i]); gcmSetDisplayBuffer(i, gcmOff[i], WIN_W*4, WIN_W, WIN_H); }
    gcmResetFlipStatus();
}
void gcmPresent(const uint32 *pix) {
    static bool firstFlip = true;
    static bool warnedStall = false;

    // Patrón de los samples estables (cairo/blitting): esperar el flip ANTERIOR
    // antes de tocar el buffer. Nunca resetear ni encolar otro flip si el
    // anterior sigue pendiente: eso llena la cola RSX y bloquea gcmSetFlip.
    ps3RenderStage("PRESENT_FLIP_WAIT");
    bool canFlip = true;
    int waitMs = 0;
    if (!firstFlip) {
        int startMs = osGetTimeMS();
        while (gcmGetFlipStatus() != 0) {
            waitMs = osGetTimeMS() - startMs;
            if (waitMs >= 5000) { // watchdog: no destruir el estado RSX
                if (!warnedStall) {
                    ps3Log("[PRESENT] flip pendiente >5s: suspension presentacion (no reset)");
                    warnedStall = true;
                }
                canFlip = false;
                break;
            }
            usleep(200);
        }
        if (canFlip) {
            waitMs = osGetTimeMS() - startMs;
            gcmResetFlipStatus(); // solo tras una finalizacion real
        }
    }

    if (canFlip) {
        warnedStall = false;
        firstFlip = false;
        ps3RenderStage("PRESENT_COPY");
        // El SW renderiza a RENDER_W x RENDER_H; ampliar a 1280x720 con
        // nearest-neighbor antes del flip. gcmCur ya esta libre.
        {
            const uint32 *src = pix;
            uint32 *dst = gcmBuf[gcmCur];
            for (int y = 0; y < WIN_H; y++) {
                const uint32 *row = src + (y * RENDER_H / WIN_H) * RENDER_W;
                uint32 *out = dst + y * WIN_W;
                for (int x = 0; x < WIN_W; x++)
                    out[x] = row[x * RENDER_W / WIN_W];
            }
        }

        ps3RenderStage("PRESENT_FLIP_SUBMIT");
        int rc = gcmSetFlip(gcmCtx, gcmCur);
        if (rc == 0) {
            rsxFlushBuffer(gcmCtx);
            gcmSetWaitFlip(gcmCtx);
        } else {
            ps3Log("[PRESENT] gcmSetFlip error=%d", rc);
        }
        gcmCur ^= 1;

        static int presentCount = 0;
        if (++presentCount % 30 == 0)
            ps3Log("[PRESENT] wait=%dms buf=%d", waitMs, gcmCur);
    }
}
#define SND_FRAME_SIZE 4
#define SND_FRAMES 1024
Sound::Frame *sndData = NULL; SDL_AudioDeviceID sdl_audiodev = 0;
void sndFill(void *ud, Uint8 *stream, int len) { (void)ud; (void)len; Sound::fill(sndData, SND_FRAMES); memcpy(stream, sndData, SND_FRAMES * SND_FRAME_SIZE); }
bool sndInit() {
    ps3SetStage("SND_INIT"); SDL_AudioSpec d = {44100, AUDIO_S16SYS, 2, 0, SND_FRAMES, 0, 0, sndFill, NULL}, o;
    sdl_audiodev = SDL_OpenAudioDevice(NULL, 0, &d, &o, 0); if (!sdl_audiodev) return false;
    sndData = new Sound::Frame[SND_FRAMES]; memset(sndData, 0, SND_FRAMES * SND_FRAME_SIZE); SDL_PauseAudioDevice(sdl_audiodev, 0); ps3Log("[AUDIO] OK freq=%d", o.freq); return true;
}
void sndFree() { if (sdl_audiodev) { SDL_PauseAudioDevice(sdl_audiodev, 1); SDL_CloseAudioDevice(sdl_audiodev); } delete[] sndData; }
vec2 joyL, joyR; uint32 joyBtns = 0;
float padAxis(uint8_t v) { int d = int(v) - 128; if (d > -32 && d < 32) return 0.0f; float f = d / 127.0f; return f < -1.0f ? -1.0f : (f > 1.0f ? 1.0f : f); }
void inputInit() { ps3SetStage("INPUT_INIT"); joyL = joyR = vec2(0); ioPadInit(7); ps3Log("[INPUT] ioPadInit OK"); }

// ==== teleport helpers ====
// Los TP no son ciegos: buscan la entidad Switch real en el level y colocan
// a Lara DELANTE de ella (segun su rotacion), mirando hacia la palanca.
// Por ahora unicamente LEVEL1 (indice 2) tiene 2 TP asignados.
struct TeleportSpot {
    int  room;
    vec3 switchPos; // posicion de la entidad switch dentro del .PHD
};

static const int LEVEL1_INDEX = 2; // TR::LVL_TR1_1 = LVL_TR1_TITLE + 2
static const TeleportSpot LEVEL1_SPOTS[] = {
    {  9, vec3(49664.0f, 7680.0f, 57856.0f) }, // palanca 1 (abre puerta)
    { 33, vec3(48640.0f, 4608.0f, 78336.0f) }, // palanca 2 (junto al lobo, puerta final)
};
static const int LEVEL1_SPOTS_COUNT = int(sizeof(LEVEL1_SPOTS) / sizeof(LEVEL1_SPOTS[0]));

static TR::LevelID g_pendingTeleportLevel = TR::LVL_MAX;
static int         g_pendingPalanca = -1;
static const float SWITCH_REACH = 376.0f; // TR::Limits::SWITCH.dz

static int teleportCount(int levelIndex) {
    return levelIndex == LEVEL1_INDEX ? LEVEL1_SPOTS_COUNT : 0;
}

static void teleportToPalanca(int levelIndex, int palanca) {
    if (teleportCount(levelIndex) == 0 || palanca < 0 || palanca >= teleportCount(levelIndex)) {
        ps3Log("[PALANCA] ERROR: no hay TP asignado levelIdx=%d palanca=%d", levelIndex, palanca);
        return;
    }
    if (!Game::level || !Game::level->players || !Game::level->players[0]) {
        ps3Log("[PALANCA] ERROR: no player");
        return;
    }

    TR::Level &lvl = Game::level->level;
    const TeleportSpot &s = LEVEL1_SPOTS[palanca];
    TR::Entity *sw = NULL;

    for (int i = 0; i < lvl.entitiesBaseCount; i++) {
        TR::Entity &e = lvl.entities[i];
        if (e.type != TR::Entity::SWITCH) continue;
        vec3 p(float(e.x), float(e.y), float(e.z));
        if ((p - s.switchPos).length2() < 2048.0f * 2048.0f) { sw = &e; break; }
    }

    if (!sw) {
        // fallback: coordenadas fijas delante de la palanca, por si el .PHD cambiase
        vec3 p = s.switchPos;
        ps3Log("[PALANCA] WARN switch no encontrado, uso fallback palanca=%d", palanca + 1);
        float angle = (palanca == 0) ? PI : PI * 0.5f;
        vec3 pos(p.x + (palanca == 0 ? 0.0f : -SWITCH_REACH), p.y, p.z + (palanca == 0 ? SWITCH_REACH : 0.0f));
        Lara *l = *Game::level->players;
        l->reset(s.room, pos, angle);
        ps3Log("[PALANCA] OK(fallback) palanca=%d pos=(%.0f,%.0f,%.0f) actualRoom=%d",
               palanca + 1, pos.x, pos.y, pos.z, l->getRoomIndex());
        return;
    }

    int dx = 0, dz = 0;
    sw->getAxis(dx, dz); // direccion a la que mira la palanca
    vec3 pos(float(sw->x) + dx * SWITCH_REACH, float(sw->y), float(sw->z) + dz * SWITCH_REACH);
    float angle = float(sw->rotation.value) * (PI * 0.5f / 16384.0f) + PI; // Lara mira hacia la palanca

    Lara *l = *Game::level->players;
    l->reset(sw->room, pos, angle);
    ps3Log("[PALANCA] OK palanca=%d switch#%d room=%d swPos=(%d,%d,%d) axis=(%d,%d) laraPos=(%.0f,%.0f,%.0f) actualRoom=%d",
           palanca + 1, int(sw - lvl.entities), sw->room, sw->x, sw->y, sw->z, dx, dz,
           pos.x, pos.y, pos.z, l->getRoomIndex());
}

// edge-triggered menu input
static uint32_t menuPrevBtns = 0;
static void menuHandleInput(padData &pd) {
    uint32_t cur = 0;
    if (pd.BTN_START)  cur |= 0x0001;
    if (pd.BTN_UP)     cur |= 0x0002;
    if (pd.BTN_DOWN)   cur |= 0x0004;
    if (pd.BTN_CROSS)  cur |= 0x0008;
    if (pd.BTN_CIRCLE) cur |= 0x0010;
    uint32_t pressed = cur & ~menuPrevBtns;
    menuPrevBtns = cur;

    if (pressed & 0x0001) { // START toggle
        cheatsOpen = !cheatsOpen;
        menuState = MENU_MAIN;
        ps3Log("[MENU] %s", cheatsOpen ? "OPEN" : "CLOSE");
        return;
    }
    if (!cheatsOpen) return;

    // O = back one level in the menu tree
    if (pressed & 0x0010) {
        if (menuState == MENU_TELEPORT_PALANCA) {
            menuState = MENU_TELEPORT_LEVEL;
        } else {
            menuState = MENU_MAIN;
        }
        ps3Log("[MENU] BACK -> state=%d", int(menuState));
        return;
    }

    if (menuState == MENU_LEVEL) {
        if (pressed & 0x0002) levelSel = (levelSel - 1 + LEVEL_COUNT) % LEVEL_COUNT;
        if (pressed & 0x0004) levelSel = (levelSel + 1) % LEVEL_COUNT;
        if (pressed & 0x0008) {
            TR::LevelID id = TR::LevelID(TR::LVL_TR1_TITLE + levelSel);
            ps3Log("[MENU] LOAD LEVEL idx=%d id=%d name=%s", levelSel, int(id), LEVEL_NAMES[levelSel]);
            cheatsOpen = false;
            if (Game::level) Game::level->loadLevel(id);
            else ps3Log("[MENU] no Game::level, cannot load");
        }
        return;
    }

    if (menuState == MENU_TELEPORT_LEVEL) {
        // Solo se navega por los niveles que tienen TP asignado (LEVEL1).
        int slot = teleportLevelSlot(teleLevelSel);
        if (pressed & 0x0002) slot = (slot - 1 + TELEPORT_LEVEL_COUNT) % TELEPORT_LEVEL_COUNT;
        if (pressed & 0x0004) slot = (slot + 1) % TELEPORT_LEVEL_COUNT;
        teleLevelSel = TELEPORT_LEVELS[slot];
        if (pressed & 0x0008) {
            TR::LevelID id = TR::LevelID(TR::LVL_TR1_TITLE + teleLevelSel);
            if (teleportCount(teleLevelSel) == 0) {
                ps3Log("[MENU] NO TPS ASIGNADOS idx=%d name=%s", teleLevelSel, LEVEL_NAMES[teleLevelSel]);
            } else {
                ps3Log("[MENU] PALANCA LIST idx=%d id=%d name=%s", teleLevelSel, int(id), LEVEL_NAMES[teleLevelSel]);
                menuState = MENU_TELEPORT_PALANCA;
                palancaSel = 0;
            }
        }
        return;
    }

    if (menuState == MENU_TELEPORT_PALANCA) {
        int tpCount = teleportCount(teleLevelSel);
        int itemCount = tpCount + 1; // + BACK
        if (pressed & 0x0002) palancaSel = (palancaSel - 1 + itemCount) % itemCount;
        if (pressed & 0x0004) palancaSel = (palancaSel + 1) % itemCount;
        if (pressed & 0x0008) {
            if (palancaSel == tpCount) {
                menuState = MENU_TELEPORT_LEVEL;
            } else {
                TR::LevelID id = TR::LevelID(TR::LVL_TR1_TITLE + teleLevelSel);
                TR::LevelID curId = Game::level ? Game::level->level.id : TR::LVL_MAX;
                ps3Log("[MENU] PALANCA %d target=%d current=%d", palancaSel + 1, int(id), int(curId));
                cheatsOpen = false;
                if (curId == id) {
                    teleportToPalanca(teleLevelSel, palancaSel);
                } else if (Game::level) {
                    Game::level->loadLevel(id);
                    g_pendingTeleportLevel = id;
                    g_pendingPalanca = palancaSel;
                }
            }
        }
        return;
    }

    // MENU_MAIN
    if (pressed & 0x0002) cheatsSel = (cheatsSel - 1 + 6) % 6;
    if (pressed & 0x0004) cheatsSel = (cheatsSel + 1) % 6;
    if (pressed & 0x0008) {
        switch (cheatsSel) {
            case 0:
                menuState = MENU_LEVEL;
                ps3Log("[MENU] LEVEL SELECT OPEN");
                break;
            case 1:
                menuState = MENU_TELEPORT_LEVEL;
                {
                    int cur = Game::level ? int(Game::level->level.id) - int(TR::LVL_TR1_TITLE) : TELEPORT_LEVELS[0];
                    teleLevelSel = TELEPORT_LEVELS[teleportLevelSlot(cur)];
                }
                ps3Log("[MENU] TELEPORT OPEN idx=%d", teleLevelSel);
                break;
            case 2:
                fpsIndex = (fpsIndex + 1) % 3;
                ps3Log("[MENU] FPS=%d", (fpsIndex == 0) ? 20 : (fpsIndex == 1 ? 30 : 60));
                menuSetFps(ps3FpsTarget());
                break;
            case 3:
                infHP = !infHP;
                ps3Log("[MENU] INF HP %s", infHP ? "ON" : "OFF");
                break;
            case 4:
                if (inventory && Game::level) {
                    inventory->addWeapons();
                    inventory->add(TR::Entity::MEDIKIT_BIG);
                    inventory->add(TR::Entity::MEDIKIT_SMALL, 2);
                    ps3Log("[CHEAT] ALL WEAPONS + MEDIKITS level=%d", int(Game::level->level.id));
                } else {
                    ps3Log("[CHEAT] ALL WEAPONS: sin nivel cargado");
                }
                break;
            case 5:
                cheatsOpen = false;
                ps3Log("[MENU] CLOSE");
                break;
        }
    }
}

void inputUpdate() {
    ps3SetStage("INPUT_UPDATE"); sysUtilCheckCallback(); padInfo pi; static padData pd; padData tmp; ioPadGetInfo(&pi);
    if (!pi.status[0]) return;
    if (ioPadGetData(0, &tmp) == 0 && tmp.len > 0) pd = tmp;
    joyBtns = (uint32(pd.button[2]) << 8) | uint32(pd.button[3]);

    // emergency exit to XMB has priority and works even with the menu open
    if (pd.BTN_SELECT && pd.BTN_START) {
        ps3Log("[PAD] SELECT+START -> quit to XMB");
        Core::isQuit = true;
        return;
    }

    bool hasAna = (pd.len >= 8) && !(pd.ANA_L_H == 0 && pd.ANA_L_V == 0 && pd.ANA_R_H == 0 && pd.ANA_R_V == 0);
    vec2 rawL = hasAna ? vec2(padAxis(pd.ANA_L_H), padAxis(pd.ANA_L_V)) : vec2(0.0f);
    vec2 rawR = hasAna ? vec2(padAxis(pd.ANA_R_H), padAxis(pd.ANA_R_V)) : vec2(0.0f);

    static uint32 prevBtns = 0; static int prevLX = 0, prevLY = 0, prevRX = 0, prevRY = 0;
    if (joyBtns != prevBtns) {
        ps3Log("[PAD-BTN] 0x%04X -> 0x%04X (X=%d O=%d []=%d /\=%d U=%d D=%d L=%d R=%d L1=%d R1=%d)", prevBtns, joyBtns, pd.BTN_CROSS, pd.BTN_CIRCLE, pd.BTN_SQUARE, pd.BTN_TRIANGLE, pd.BTN_UP, pd.BTN_DOWN, pd.BTN_LEFT, pd.BTN_RIGHT, pd.BTN_L1, pd.BTN_R1);
        prevBtns = joyBtns;
    }
    static int lastJoyLogMs = 0;
    if (osGetTimeMS() - lastJoyLogMs >= 500 &&
        (abs(int(rawL.x * 100) - prevLX) >= 5 || abs(int(rawL.y * 100) - prevLY) >= 5 ||
         abs(int(rawR.x * 100) - prevRX) >= 5 || abs(int(rawR.y * 100) - prevRY) >= 5)) {
        lastJoyLogMs = osGetTimeMS();
        ps3Log("[PAD-JOY] L=(%.2f,%.2f) R=(%.2f,%.2f) raw=(%d,%d,%d,%d)", rawL.x, rawL.y, rawR.x, rawR.y, pd.ANA_L_H, pd.ANA_L_V, pd.ANA_R_H, pd.ANA_R_V);
        prevLX = int(rawL.x * 100); prevLY = int(rawL.y * 100);
        prevRX = int(rawR.x * 100); prevRY = int(rawR.y * 100);
    }

    menuHandleInput(pd);

    // while the cheat menu is open, feed ONLY neutral input to the game
    if (cheatsOpen) {
        joyL = joyR = vec2(0.0f);
        Input::setJoyDown(0, jkA, 0); Input::setJoyDown(0, jkX, 0);
        Input::setJoyDown(0, jkY, 0); Input::setJoyDown(0, jkB, 0);
        Input::setJoyDown(0, jkLB, 0); Input::setJoyDown(0, jkRB, 0);
        Input::setJoyDown(0, jkLT, 0); Input::setJoyDown(0, jkRT, 0);
        Input::setJoyDown(0, jkUp, 0); Input::setJoyDown(0, jkDown, 0);
        Input::setJoyDown(0, jkLeft, 0); Input::setJoyDown(0, jkRight, 0);
        Input::setJoyDown(0, jkSelect, 0); Input::setJoyDown(0, jkStart, 0);
        Input::setJoyPos(0, jkL, vec2(0.0f)); Input::setJoyPos(0, jkR, vec2(0.0f));
        return;
    }

    joyL = rawL; joyR = rawR;
    Input::setJoyDown(0, jkA, pd.BTN_CROSS ? 1 : 0); Input::setJoyDown(0, jkX, pd.BTN_SQUARE ? 1 : 0);
    Input::setJoyDown(0, jkY, pd.BTN_TRIANGLE ? 1 : 0); Input::setJoyDown(0, jkB, pd.BTN_CIRCLE ? 1 : 0);
    Input::setJoyDown(0, jkLB, pd.BTN_L1 ? 1 : 0); Input::setJoyDown(0, jkRB, pd.BTN_R1 ? 1 : 0);
    Input::setJoyDown(0, jkLT, pd.BTN_L2 ? 1 : 0); Input::setJoyDown(0, jkRT, pd.BTN_R2 ? 1 : 0);
    Input::setJoyDown(0, jkUp, pd.BTN_UP ? 1 : 0); Input::setJoyDown(0, jkDown, pd.BTN_DOWN ? 1 : 0);
    Input::setJoyDown(0, jkLeft, pd.BTN_LEFT ? 1 : 0); Input::setJoyDown(0, jkRight, pd.BTN_RIGHT ? 1 : 0);
    Input::setJoyDown(0, jkSelect, pd.BTN_SELECT ? 1 : 0); Input::setJoyDown(0, jkStart, pd.BTN_START ? 1 : 0);
    Input::setJoyPos(0, jkL, joyL); Input::setJoyPos(0, jkR, joyR);
}
void chkFile(const char *p) { struct stat s; ps3Log(stat(p, &s) == 0 ? "[FILE] OK %s (%ldB)" : "[FILE] FALTA %s", p, (long)s.st_size); }

static void ps3CrashHandler(int sig) {
    char buf[160];
    sprintf(buf, "\n[CRASH] signal=%d stage=%s\n", sig, g_stage);
    ps3DiagWrite(buf, (int)strlen(buf));
    _exit(1);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv; ps3LogInit(); ps3DiagInit();
    signal(SIGSEGV, ps3CrashHandler); signal(SIGILL, ps3CrashHandler);
    signal(SIGFPE, ps3CrashHandler); signal(SIGABRT, ps3CrashHandler);
    ps3HeartbeatStart(); ps3SetStage("SYSMODULE");
    ps3Log("[SYS] PNGDEC=0x%x FS=0x%x", sysModuleLoad(SYSMODULE_PNGDEC), sysModuleLoad(SYSMODULE_FS));
    gcmInitVideo(); ps3SetStage("SDL_AUDIO"); SDL_Init(SDL_INIT_AUDIO);
    uint32 *pix = new uint32[RENDER_W * RENDER_H]; memset(pix, 0, RENDER_W * RENDER_H * 4);
    Core::width = RENDER_W; Core::height = RENDER_H; GAPI::swColor = pix; GAPI::setBackbuffer(pix, RENDER_W, RENDER_H); GAPI::resize();
    for (int i = 0; i < RENDER_W * RENDER_H; i++) pix[i] = 0xFF14344B;
    for (int y = 255; y < 285; y++) for (int x = 255; x < 705; x++) pix[y * RENDER_W + x] = 0xFFD4AF37;
    gcmPresent(pix); ps3Log("[VIDEO-TEST] GCM nativo 1280x720 listo!");
    strcpy(contentDir, "/dev_hdd0/game/OPENLARA0/USRDIR/data/"); strcpy(cacheDir, "/dev_hdd0/openlara_ps3/"); strcpy(saveDir, cacheDir);
    chkFile("/dev_hdd0/game/OPENLARA0/USRDIR/data/level/TITLE.PHD");
    chkFile("/dev_hdd0/game/OPENLARA0/USRDIR/data/textures/TITLEH.PCX");
    chkFile("/dev_hdd0/game/OPENLARA0/USRDIR/data/level/LEVEL1.PHD");
    timeval t; gettimeofday(&t, NULL); startTime = t.tv_sec; sndInit(); inputInit();
    ps3SetStage("GAME_INIT"); Core::settings.audio.music = 20; Game::init((char*)"level/TITLE.PHD");
    ps3SetStage("MAIN_LOOP"); int fc = 0; Game::render(); gcmPresent(pix);
    int lastGameMs = osGetTimeMS();
    g_ps3FpsLastMs = lastGameMs;
    ps3Log("[CAP] target=%d period=%dms (reloj real, pad leido cada frame)", ps3FpsTarget(), 1000 / ps3FpsTarget());
    while (!Core::isQuit) {
        inputUpdate(); // pad/menu siempre, incluso en los frames omitidos

        // FPS real = present frames por segundo (lo que ve el jugador), no
        // solo las actualizaciones de logica del limitador.
        g_ps3FpsFrames++;
        {
            int tm = osGetTimeMS();
            if (tm - g_ps3FpsLastMs >= 500) {
                menuSetFps(g_ps3FpsFrames * 1000 / (tm - g_ps3FpsLastMs));
                g_ps3FpsFrames = 0;
                g_ps3FpsLastMs = tm;
            }
        }

        int period = 1000 / ps3FpsTarget(); // 50 / 33 / 16 ms
        int now = osGetTimeMS();
        int due = lastGameMs + period;     // siguiente slot fijo, sin drift
        if (now < due) {
            int wait = due - now;
            if (wait > 2) wait = 2; // no quemar PPU, pero seguir leyendo el mando
            usleep(wait * 1000);
            continue;
        }
        lastGameMs = due;
        // Si el render tardo mas de un periodo, no acumular deuda (evita
        // encadenar frames atrasados y que 20 fps se dispare a 30).
        if (now - lastGameMs > period) lastGameMs = now;

        ps3SetStage("UPDATE_ENTER");
        if (Game::update()) {
            ps3SetStage("GAME_RENDER");
            if (g_pendingPalanca >= 0 && Game::level && Game::level->level.id == g_pendingTeleportLevel) {
                int p = g_pendingPalanca;
                g_pendingPalanca = -1;
                g_pendingTeleportLevel = TR::LVL_MAX;
                teleportToPalanca(int(Game::level->level.id) - int(TR::LVL_TR1_TITLE), p);
            }
            if (infHP && Game::level && Game::level->players && Game::level->players[0]) {
                Lara *l = *Game::level->players;
                if (l->health < LARA_MAX_HEALTH) {
                    ps3Log("[CHEAT] INF_HP refill hp=%.0f -> %.0f", l->health, LARA_MAX_HEALTH);
                    l->health = LARA_MAX_HEALTH;
                }
            }
            Game::render();
            // contador de FPS real (y menu si esta abierto) se dibuja sobre el
            // framebuffer ya renderizado, antes del flip.
            menuDraw(pix);
            gcmPresent(pix);

            if (fc == 0 || ++fc % 30 == 0) {
                Lara *lara = Game::level ? Game::level->players[0] : NULL;
                ps3Log("[GAME] F#%d cap=%d period=%d | hp=%.0f oxy=%.1f dozy=%d stand=%d state=%d | pos=(%.0f,%.0f,%.0f) vel=(%.1f,%.1f,%.1f) | water=(%.0f,%.0f) dt=%.4f | btns=0x%X joyL=(%.2f,%.2f)",
                    fc, ps3FpsTarget(), period,
                    lara ? lara->health : -1.0f, lara ? lara->oxygen : -1.0f, lara ? (int)lara->dozy : -1,
                    lara ? (int)lara->stand : -1, lara ? lara->state : -1,
                    lara ? lara->pos.x : 0.0f, lara ? lara->pos.y : 0.0f, lara ? lara->pos.z : 0.0f,
                    lara ? lara->velocity.x : 0.0f, lara ? lara->velocity.y : 0.0f, lara ? lara->velocity.z : 0.0f,
                    lara ? lara->waterLevel : 0.0f, lara ? lara->waterDepth : 0.0f, Core::deltaTime,
                    joyBtns, joyL.x, joyL.y);
            }
        }
    }
    ioPadEnd(); sndFree(); Game::deinit(); delete[] pix; SDL_Quit(); ps3LogFree(); return 0;
}
void* osMutexInit() { return SDL_CreateMutex(); } void osMutexFree(void *o) { if (o) SDL_DestroyMutex((SDL_mutex*)o); }
void osMutexLock(void *o) { if (o) SDL_LockMutex((SDL_mutex*)o); } void osMutexUnlock(void *o) { if (o) SDL_UnlockMutex((SDL_mutex*)o); }
void* osRWLockInit() { return SDL_CreateMutex(); } void osRWLockFree(void *o) { if (o) SDL_DestroyMutex((SDL_mutex*)o); }
void osRWLockRead(void *o) { if (o) SDL_LockMutex((SDL_mutex*)o); } void osRWUnlockRead(void *o) { if (o) SDL_UnlockMutex((SDL_mutex*)o); }
void osRWLockWrite(void *o) { if (o) SDL_LockMutex((SDL_mutex*)o); } void osRWUnlockWrite(void *o) { if (o) SDL_UnlockMutex((SDL_mutex*)o); }
