/* Runs the real _rwD3D9RWSetRasterStage from gta_sa.exe with a stand-in for the Direct3D device, before and after the
 * guard is installed.   test_texture_guard.exe <gta_sa.exe> */
#define TEXTURE_GUARD_TEST
#include "texture_guard.c"
#include <setjmp.h>
#include <stdio.h>

#define REMEMBERED (*(uint32_t *)0xC9A508)
#define EXTENSION_OFFSET (*(uint32_t *)0xB4E9E0)
#define DEVICE (*(void ***)0xC97C28)
static uint8_t g_space[0x900000]; /* the test is at the address of the game, and this is where its code and data go */
static jmp_buf g_back;
static uint32_t g_texture, g_sets, g_fault;
static int g_failed;
static LONG CALLBACK on_fault(EXCEPTION_POINTERS *e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    g_fault = e->ContextRecord->Eip;
    longjmp(g_back, 1);
}
static HRESULT WINAPI set_texture(void *device, DWORD stage, uint32_t texture) {
    (void)device; (void)stage;
    g_texture = texture; g_sets++;
    return 0;
}
static int call(uint32_t raster) {
    g_fault = 0;
    if (setjmp(g_back)) return -1;
    return ((SetRasterStage)(void *)SET_RASTER_STAGE)(raster, 0);
}
static void check(int ok, const char *what) { printf("%s  %s\n", ok ? "ok    " : "FAILED", what); g_failed += !ok; }
static void normal(uint32_t raster) {
    REMEMBERED = UNKNOWN_RASTER;
    g_sets = 0;
    check(call(raster) != -1 && REMEMBERED == raster && g_texture == 0x1234 && g_sets == 1, "  a raster is set");
    call(raster);
    check(g_sets == 1, "  the same raster is not set twice");
    check(call(0) != -1 && REMEMBERED == 0 && g_texture == 0 && g_sets == 2, "  no raster is set");
}

int main(int argc, char **argv) {
    static void *functions[128], **device = functions;
    static uint8_t raster[0x60];
    setvbuf(stdout, NULL, _IONBF, 0);
    uintptr_t first = (uintptr_t)g_space, last = first + sizeof g_space;
    DWORD old;
    if (argc < 2 || first > SET_RASTER_STAGE || last < 0xC9A600 || !VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old)) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    static uint8_t header[0x1000];
    fread(header, 1, sizeof header, f);
    const IMAGE_NT_HEADERS32 *nt = (void *)(header + ((IMAGE_DOS_HEADER *)header)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (s[i].VirtualAddress + s[i].SizeOfRawData > 0x1200000) continue;
        uintptr_t from = 0x400000 + s[i].VirtualAddress, to = from + s[i].SizeOfRawData, start = from < first ? first : from;
        if (to > last) to = last;
        if (start >= to) continue;
        fseek(f, (long)(s[i].PointerToRawData + (start - from)), SEEK_SET);
        fread((void *)start, 1, to - start, f);
    }
    fclose(f);
    AddVectoredExceptionHandler(1, on_fault);
    functions[0x104 / 4] = (void *)set_texture;
    DEVICE = (void **)&device;
    EXTENSION_OFFSET = 0x34;
    *(uint32_t *)(raster + 0x34) = 0x1234;
    printf("Without the guard:\n");
    normal((uint32_t)raster);
    check(call(UNKNOWN_RASTER) == -1 && g_fault == 0x7FDCFC, "  -1 crashes at 7FDCFC, as in the crash report");
    strcpy(g_log, "texture_guard_test.log");
    check(install(), "the guard is installed");
    printf("With the guard:\n");
    normal((uint32_t)raster);
    call((uint32_t)raster);
    g_sets = 0;
    check(call(UNKNOWN_RASTER) == 1 && REMEMBERED == (uint32_t)raster && !g_sets, "  -1 changes nothing");
    REMEMBERED = UNKNOWN_RASTER;
    check(call((uint32_t)raster) != -1 && g_sets == 1, "  a raster is set again after Proper Shaders writes -1");
    printf("%d failed\n", g_failed);
    return g_failed;
}
