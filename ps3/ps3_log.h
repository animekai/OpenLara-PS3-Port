#ifndef PS3_LOG_H
#define PS3_LOG_H
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <SDL2/SDL.h>
#ifndef PKG_BUILD_STAMP
#define PKG_BUILD_STAMP "v0.1 (dev)"
#endif
#ifndef PKG_FILE_NAME
#define PKG_FILE_NAME "OpenLara_PS3_v0.1.pkg"
#endif
static FILE *g_logFile = NULL;
static SDL_mutex *g_logMutex = NULL;
static volatile bool g_logEnabled = false;
static char g_stage[128] = "BOOT";
static int  g_diagFd = -1;
static inline void ps3SetStage(const char *s) { if (s) { strncpy(g_stage, s, 127); g_stage[127] = 0; } }

// Diagnóstico de emergencia: escritura raw, sin stdio ni mutex, para que
// funcione incluso si el log principal se bloquea o el proceso muere.
static inline void ps3DiagInit() {
    g_diagFd = open("/dev_hdd0/openlara_diag.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
}
static inline void ps3DiagWrite(const char *buf, int len) {
    if (g_diagFd >= 0 && len > 0) (void)write(g_diagFd, buf, len);
}
static inline void ps3DiagMsg(const char *msg) { ps3DiagWrite(msg, (int)strlen(msg)); }
static inline void ps3Log(const char *fmt, ...) {
    if (!g_logEnabled) return;
    // Sin mutex: si el hilo principal muere/bloquea mientras lo tiene, el
    // heartbeat también se congela y el log deja de decir en qué fase está.
    if (!g_logFile) { g_logFile = fopen("/dev_hdd0/openlara_ps3.log", "a"); }
    if (g_logFile) {
        time_t now = time(NULL); struct tm *t = localtime(&now); char tb[32] = "00:00:00";
        if (t) strftime(tb, sizeof(tb), "%H:%M:%S", t);
        fprintf(g_logFile, "[%s] [%s] ", tb, PKG_BUILD_STAMP);
        va_list a; va_start(a, fmt); vfprintf(g_logFile, fmt, a); va_end(a);
        fprintf(g_logFile, "\n"); fflush(g_logFile);
    }
}
static inline void ps3LogEnable() { if (!g_logEnabled) { g_logEnabled = true; ps3Log("=== LOG ACTIVADO POR USUARIO (L3+R3) ==="); } }
static inline void ps3LogInit() { FILE *f = fopen("/dev_hdd0/openlara_ps3.log", "w"); if (f) { fprintf(f, "PKG_FILE_NAME=%s\n", PKG_FILE_NAME); fclose(f); } g_logMutex = SDL_CreateMutex(); g_logEnabled = true; ps3Log("INICIO - %s", PKG_BUILD_STAMP); }
static inline void ps3LogFree() {
    if (g_logEnabled) ps3Log("CIERRE LIMPIO DEL SISTEMA - %s", PKG_BUILD_STAMP);
    if (g_logFile) { fclose(g_logFile); g_logFile = NULL; }
    if (g_logMutex) { SDL_DestroyMutex(g_logMutex); g_logMutex = NULL; }
}
static inline int ps3HeartbeatThread(void *data) {
    (void)data;
    while (g_logEnabled) {
        SDL_Delay(500);
        if (!g_logEnabled) break;
        time_t now = time(NULL); struct tm *t = localtime(&now); char tb[32] = "00:00:00";
        if (t) strftime(tb, sizeof(tb), "%H:%M:%S", t);
        char raw[192];
        sprintf(raw, "[%s] [HEARTBEAT-RAW] stage=%s\n", tb, g_stage);
        ps3DiagWrite(raw, (int)strlen(raw)); // primero: nunca depende de stdio
        ps3Log("[HEARTBEAT] stage=%s", g_stage);
    }
    return 0;
}
static inline void ps3HeartbeatStart() { SDL_CreateThread(ps3HeartbeatThread, "heartbeat", NULL); }
// called from level.h render path to pinpoint the exact freeze location
static inline void ps3RenderStage(const char *s) { ps3SetStage(s); }
#endif