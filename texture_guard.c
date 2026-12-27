/* AppRecipes.TextureGuard.asi 1.0.0: ignores a raster of -1 in GTA San Andreas 1.0 US.
 *
 * RenderWare remembers the raster of each texture stage. Proper Shaders writes -1 there after it has drawn with
 * Direct3D, so that the next raster is always set again. Weapons on Straps reads the remembered raster before it draws a
 * strap and sets it again afterwards. When that raster is -1, the game reads memory at that address and crashes.
 *
 * -1 means that the raster is not known, so there is nothing to set. We return at the start of
 * _rwD3D9RWSetRasterStage, and RenderWare still remembers the raster that was set last.
 *
 * AppRecipes.TextureGuard.log, next to the .asi, contains the first time that this happens. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <string.h>

#define SET_RASTER_STAGE 0x7FDCD0u /* int __cdecl _rwD3D9RWSetRasterStage(RwRaster *, uint32_t stage) */
#define UNKNOWN_RASTER 0xFFFFFFFFu

typedef int(__cdecl *SetRasterStage)(uint32_t raster, uint32_t stage);

static const uint8_t START[] = {0x8B, 0x54, 0x24, 0x04, 0x55}; /* mov edx, [esp+4]; push ebp */
static SetRasterStage g_original;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static int __cdecl set_raster_stage(uint32_t raster, uint32_t stage) {
    static int logged;
    if (raster != UNKNOWN_RASTER) return g_original(raster, stage);
    if (!logged) {
        logged = 1;
        log_line("A mod set the raster -1 in stage %u, and we ignored it.", stage);
    }
    return 1;
}

static void write_jump(uint8_t *at, const void *target) {
    int32_t offset = (int32_t)((const uint8_t *)target - (at + 5));
    at[0] = 0xE9;
    memcpy(at + 1, &offset, sizeof offset);
}

static int install(void) {
    uint8_t *code = (uint8_t *)SET_RASTER_STAGE;
    DWORD protection;
    if (memcmp(code, START, sizeof START)) return 0;
    uint8_t *start = VirtualAlloc(NULL, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!start) return 0;
    memcpy(start, START, sizeof START);
    write_jump(start + sizeof START, code + sizeof START);
    g_original = (SetRasterStage)(void *)start;
    if (!VirtualProtect(code, sizeof START, PAGE_EXECUTE_READWRITE, &protection)) return 0;
    write_jump(code, (void *)set_raster_stage);
    VirtualProtect(code, sizeof START, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, sizeof START);
    return 1;
}

#ifndef TEXTURE_GUARD_TEST
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        log_line(install() ? "1.0.0 on." : "1.0.0 off: the game code is not what we expect.");
    }
    return TRUE;
}
#endif
