#ifndef PS3_MENU_H
#define PS3_MENU_H

#include <string.h>
#include <stdio.h>
#include "ps3_log.h"

// ==== small 5x7 bitmap font (uppercase + digits + few symbols) ====
static const unsigned char g_font5x7[][5] = {
    {' ',' ',' ',' ',' '}, // 0x20 space
    {' ',' ',' ','0','0'}, // ! (approx)
    {'0','0',' ','0','0'}, // "
    {'0','0','1','0','1'}, // #
    {'0','1','1','0','0'}, // $
    {'1','1','0','1','1'}, // %
    {'0','1','1','1','0'}, // &
    {' ',' ','0','0',' '}, // '
    {' ','1','0','0','1'}, // (
    {'1','0','0','1',' '}, // )
    {'1','0','1','0','1'}, // *
    {'0','1','1','1','0'}, // +
    {' ',' ','0','0',' '}, // ,
    {' ','1','1','1',' '}, // -
    {' ',' ',' ','0',' '}, // .
    {'0','0','0','0','0'}, // /
    {'0','1','1','1','0'}, // 0
    {'0','0','1','0','0'}, // 1
    {'1','0','1','1','1'}, // 2
    {'1','0','1','0','1'}, // 3
    {'1','1','0','0','1'}, // 4
    {'1','1','1','0','1'}, // 5
    {'1','1','1','1','1'}, // 6
    {'1','0','0','0','0'}, // 7
    {'1','1','1','1','1'}, // 8
    {'1','1','0','0','1'}, // 9
    {' ','0','0','0',' '}, // :
    {' ','0','0','0','0'}, // ;
    {' ','0','1','0','0'}, // <
    {' ','1','0','1','0'}, // =
    {' ','0','0','1','0'}, // >
    {'1','1','0','0','1'}, // ?
    {'0','1','1','0','0'}, // @
    {'0','1','1','1','1'}, // A
    {'1','1','1','1','1'}, // B (approx)
    {'0','0','0','0','1'}, // C
    {'1','1','1','1','0'}, // D
    {'0','0','0','0','1'}, // E
    {'0','0','0','0','0'}, // F
    {'0','0','1','0','0'}, // G
    {'1','0','1','0','1'}, // H
    {'0','0','1','0','0'}, // I
    {'0','0','0','0','1'}, // J
    {'1','0','1','0','1'}, // K
    {'1','0','0','0','0'}, // L
    {'1','1','1','0','1'}, // M
    {'1','1','1','1','1'}, // N
    {'0','0','0','0','0'}, // O
    {'0','0','1','1','1'}, // P
    {'0','0','0','0','0'}, // Q
    {'0','0','1','1','1'}, // R
    {'0','0','0','1','0'}, // S
    {'0','0','0','0','1'}, // T
    {'1','0','0','0','1'}, // U
    {'1','0','0','0','0'}, // V
    {'1','0','1','0','1'}, // W
    {'1','1','0','1','1'}, // X
    {'1','1','0','0','0'}, // Y
    {'1','0','1','0','1'}, // Z
};

// simpler: use a hardcoded 8x8 font for the exact strings we need
// Each glyph 8 rows, bit 7..0 = left..right
static const unsigned char g_font8[][8] = {
    // space
    {0,0,0,0,0,0,0,0},
    // A
    {0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00},
    // B
    {0x3E,0x33,0x33,0x3E,0x33,0x33,0x3E,0x00},
    // C
    {0x0E,0x1B,0x30,0x30,0x30,0x1B,0x0E,0x00},
    // D
    {0x3E,0x33,0x33,0x33,0x33,0x33,0x3E,0x00},
    // E
    {0x3F,0x30,0x30,0x3E,0x30,0x30,0x3F,0x00},
    // F
    {0x3F,0x30,0x30,0x3E,0x30,0x30,0x30,0x00},
    // G
    {0x0E,0x1B,0x30,0x37,0x33,0x33,0x0F,0x00},
    // H
    {0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00},
    // I
    {0x3E,0x0C,0x0C,0x0C,0x0C,0x0C,0x3E,0x00},
    // J
    {0x0F,0x06,0x06,0x06,0x36,0x36,0x1C,0x00},
    // K
    {0x33,0x36,0x3C,0x38,0x3C,0x36,0x33,0x00},
    // L
    {0x30,0x30,0x30,0x30,0x30,0x30,0x3F,0x00},
    // M
    {0x33,0x7F,0x7F,0x33,0x33,0x33,0x33,0x00},
    // N
    {0x33,0x73,0x73,0x7B,0x6F,0x67,0x63,0x00},
    // O
    {0x0E,0x1B,0x33,0x33,0x33,0x1B,0x0E,0x00},
    // P
    {0x3E,0x33,0x33,0x3E,0x30,0x30,0x30,0x00},
    // Q
    {0x0E,0x1B,0x33,0x33,0x3B,0x1E,0x0D,0x00},
    // R
    {0x3E,0x33,0x33,0x3E,0x3C,0x36,0x33,0x00},
    // S
    {0x0F,0x30,0x30,0x0E,0x01,0x01,0x3E,0x00},
    // T
    {0x3F,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x00},
    // U
    {0x33,0x33,0x33,0x33,0x33,0x33,0x0E,0x00},
    // V
    {0x33,0x33,0x33,0x33,0x1B,0x1B,0x0C,0x00},
    // W
    {0x33,0x33,0x33,0x7F,0x7F,0x33,0x33,0x00},
    // X
    {0x33,0x33,0x1B,0x0C,0x0C,0x1B,0x33,0x00},
    // Y
    {0x33,0x33,0x1B,0x0C,0x0C,0x0C,0x0C,0x00},
    // Z
    {0x3F,0x01,0x06,0x0C,0x18,0x30,0x3F,0x00},
    // 0..9
    {0x0E,0x1B,0x33,0x33,0x33,0x1B,0x0E,0x00}, // 0
    {0x0C,0x1C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // 1
    {0x1E,0x33,0x03,0x06,0x0C,0x18,0x3F,0x00}, // 2
    {0x3E,0x03,0x03,0x0E,0x03,0x03,0x3E,0x00}, // 3
    {0x06,0x0E,0x1E,0x36,0x3F,0x06,0x06,0x00}, // 4
    {0x3F,0x30,0x30,0x3E,0x03,0x03,0x3E,0x00}, // 5
    {0x0E,0x1B,0x30,0x3E,0x33,0x33,0x0E,0x00}, // 6
    {0x3F,0x03,0x06,0x0C,0x18,0x18,0x18,0x00}, // 7
    {0x0E,0x1B,0x1B,0x0E,0x1B,0x1B,0x0E,0x00}, // 8
    {0x0E,0x1B,0x33,0x0F,0x03,0x03,0x0E,0x00}, // 9
    // ':' index 38
    {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00,0x00},
    // '-' index 39
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00,0x00},
    // '.' index 40
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00},
    // '/' index 41
    {0x03,0x03,0x06,0x0C,0x18,0x30,0x30,0x00},
    // '_' index 42
    {0x00,0x00,0x00,0x00,0x00,0x00,0x3F,0x00},
    // '(' index 43
    {0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00},
    // ')' index 44
    {0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00},
    // '+' index 45
    {0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00},
    // '>' index 46
    {0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00},
    // '<' index 47
    {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00},
};

static inline int fontIndex(char c) {
    if (c == ' ') return 0;
    if (c >= 'A' && c <= 'Z') return 1 + (c - 'A');
    if (c >= 'a' && c <= 'z') return 1 + (c - 'a');
    if (c >= '0' && c <= '9') return 27 + (c - '0');
    if (c == ':') return 38;
    if (c == '-') return 39;
    if (c == '.') return 40;
    if (c == '/') return 41;
    if (c == '_') return 42;
    if (c == '(') return 43;
    if (c == ')') return 44;
    if (c == '+') return 45;
    if (c == '>') return 46;
    if (c == '<') return 47;
    return 0;
}

// El menu se dibuja en el buffer SW de 960x540; las coordenadas internas
// siguen siendo las de 1280x720, asi que se escalan aqui una sola vez.
#define MENU_RW 960
#define MENU_RH 540
static void menuFillRect(uint32_t *pix, int x, int y, int w, int h, uint32_t color) {
    x = x * MENU_RW / 1280; y = y * MENU_RH / 720;
    w = (w * MENU_RW + 1279) / 1280; h = (h * MENU_RH + 719) / 720;
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= MENU_RH) continue;
        for (int i = x; i < x + w; i++) {
            if (i < 0 || i >= MENU_RW) continue;
            pix[j * MENU_RW + i] = color;
        }
    }
}

static void menuText(uint32_t *pix, int x, int y, const char *text, uint32_t color, int scale = 2) {
    int cx = x;
    for (const char *p = text; *p; p++) {
        int idx = fontIndex(*p);
        const unsigned char *g = g_font8[idx];
        for (int row = 0; row < 8; row++)
            for (int col = 0; col < 8; col++)
                if (g[row] & (1 << (7 - col)))
                    menuFillRect(pix, cx + col * scale, y + row * scale, scale + 1, scale + 1, color);
        cx += 9 * scale;
    }
}

// ==== cheat menu state ====
enum MenuState { MENU_MAIN = 0, MENU_LEVEL, MENU_TELEPORT_LEVEL, MENU_TELEPORT_PALANCA };

static bool  cheatsOpen = false;
static int   cheatsSel  = 0;   // main: 0=LEVEL SELECT, 1=TELEPORT, 2=FPS, 3=INF HP, 4=ALL WEAPONS, 5=CLOSE
static int   levelSel   = 0;
static int   teleLevelSel = 0;
static int   palancaSel = 0;   // 0=PALANCA 1, 1=PALANCA 2
static int   fpsIndex   = 2;   // 0=20, 1=30, 2=60
static int ps3FpsTarget() { return fpsIndex == 0 ? 20 : (fpsIndex == 1 ? 30 : 60); }
static bool  infHP      = false;   // HP normal: permite ahogarse y recibir daño
static MenuState menuState = MENU_MAIN;

static const char *LEVEL_NAMES[] = {
    "TITLE", "GYM", "LEVEL1", "LEVEL2", "LEVEL3A", "LEVEL3B", "CUT1",
    "LEVEL4", "LEVEL5", "LEVEL6", "LEVEL7A", "LEVEL7B", "CUT2",
    "LEVEL8A", "LEVEL8B", "LEVEL8C", "LEVEL10A", "CUT3", "LEVEL10B",
    "CUT4", "LEVEL10C", "EGYPT", "CAT", "END", "END2"
};
static const int LEVEL_COUNT = sizeof(LEVEL_NAMES) / sizeof(LEVEL_NAMES[0]);

// Niveles con teleports asignados. Por ahora SOLO LEVEL1 (indice 2).
// El menu TELEPORT no muestra el resto de niveles sin TP.
static const int TELEPORT_LEVELS[] = { 2 };
static const int TELEPORT_LEVEL_COUNT = sizeof(TELEPORT_LEVELS) / sizeof(TELEPORT_LEVELS[0]);
static int teleportLevelSlot(int levelIdx) {
    for (int i = 0; i < TELEPORT_LEVEL_COUNT; i++)
        if (TELEPORT_LEVELS[i] == levelIdx) return i;
    return 0;
}

static const uint32_t COL_BG    = 0xFF000000;
static const uint32_t COL_BORDER= 0xFFD4AF37;
static const uint32_t COL_TEXT  = 0xFFFFFFFF;
static const uint32_t COL_SEL   = 0xFFFFA500;
static const uint32_t COL_DIM   = 0xFF888888;

static void menuDrawLevelList(uint32_t *pix, const char *title, int sel) {
    menuText(pix, 320, 120, title, COL_BORDER, 2);
    int start = sel > 4 ? sel - 4 : 0;
    for (int i = 0; i < 8 && (start + i) < LEVEL_COUNT; i++) {
        int idx = start + i;
        uint32_t c = (idx == sel) ? COL_SEL : COL_TEXT;
        menuText(pix, 340, 180 + i * 40, LEVEL_NAMES[idx], c, 2);
    }
    menuText(pix, 320, 560, "UP/DN SELECT  X OK  O BACK", COL_DIM, 1);
}

// Lista de niveles con teleport: por ahora solo LEVEL1.
static void menuDrawTeleportList(uint32_t *pix, int sel) {
    menuText(pix, 320, 120, "TELEPORT", COL_BORDER, 2);
    for (int i = 0; i < TELEPORT_LEVEL_COUNT; i++) {
        int idx = TELEPORT_LEVELS[i];
        uint32_t c = (idx == sel) ? COL_SEL : COL_TEXT;
        menuText(pix, 340, 180 + i * 40, LEVEL_NAMES[idx], c, 2);
    }
    menuText(pix, 320, 560, "UP/DN SELECT  X OK  O BACK", COL_DIM, 1);
}

// FPS real dibujado por el propio menu: se actualiza siempre que se abre el
// menu o se pulsa X en FPS. No depende de la fuente del motor (atlas CommonTex).
static int g_ps3FpsShown = 0;
static int g_ps3FpsFrames = 0;
static int g_ps3FpsLastMs = 0;
static void menuSetFps(int fps) { g_ps3FpsShown = fps; }

static void menuDrawFps(uint32_t *pix) {
    char buf[16];
    int fps = g_ps3FpsShown;
    sprintf(buf, "%d/%d FPS", fps, ps3FpsTarget());
    // esquina superior derecha (coordenadas logicas 1280x720)
    menuFillRect(pix, 1060, 12, 208, 26, 0xFF000000);
    menuText(pix, 1072, 16, buf, fps >= ps3FpsTarget() ? COL_BORDER : COL_SEL, 1);
}

static void menuDraw(uint32_t *pix) {
    menuDrawFps(pix); // contador siempre visible, tambien con el menu cerrado
    if (!cheatsOpen) return;
    menuFillRect(pix, 300, 100, 680, 520, COL_BG);
    menuFillRect(pix, 300, 100, 680, 4, COL_BORDER);
    menuFillRect(pix, 300, 616, 680, 4, COL_BORDER);
    menuFillRect(pix, 300, 100, 4, 520, COL_BORDER);
    menuFillRect(pix, 976, 100, 4, 520, COL_BORDER);

    if (menuState == MENU_LEVEL) {
        menuDrawLevelList(pix, "LEVEL SELECT", levelSel);
    } else if (menuState == MENU_TELEPORT_LEVEL) {
        menuDrawTeleportList(pix, teleLevelSel);
    } else if (menuState == MENU_TELEPORT_PALANCA) {
        char title[48];
        sprintf(title, "PALANCAS - %s", LEVEL_NAMES[teleLevelSel]);
        menuText(pix, 320, 120, title, COL_BORDER, 2);
        const char *items[] = { "PALANCA 1", "PALANCA 2", "BACK" };
        for (int i = 0; i < 3; i++) {
            uint32_t c = (i == palancaSel) ? COL_SEL : COL_TEXT;
            menuText(pix, 360, 240 + i * 60, items[i], c, 2);
        }
        menuText(pix, 320, 560, "UP/DN SELECT  X USE  O BACK", COL_DIM, 1);
    } else {
        menuText(pix, 320, 120, "CHEAT MENU", COL_BORDER, 2);
        const char *fps[] = { "FPS 20", "FPS 30", "FPS 60" };
        const char *hp[]  = { "INF HP OFF", "INF HP ON" };
        char fpsItem[24], hpItem[24];
        sprintf(fpsItem, "%s", fps[fpsIndex]);
        sprintf(hpItem, "%s", hp[infHP ? 1 : 0]);
        const char *items[] = { "LEVEL SELECT", "TELEPORT", fpsItem, hpItem, "ALL WEAPONS", "CLOSE" };
        for (int i = 0; i < 6; i++) {
            uint32_t c = (i == cheatsSel) ? COL_SEL : COL_TEXT;
            menuText(pix, 340, 200 + i * 60, items[i], c, 2);
        }
        menuText(pix, 320, 560, "UP/DN SELECT  X USE  START CLOSE", COL_DIM, 1);
    }
}

#endif
