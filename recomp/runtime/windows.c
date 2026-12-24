/* The operating system: Windows. See os.h. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <SDL3/SDL.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os.h"

/* The self-test (selftest.c) only runs on Linux. */
int selftest_active;
void selftest_run(void) {}
int selftest_key(int take, uint16_t *key) { (void)take; (void)key; return -1; }

/* The game's files are binary; without this Windows would change their line ends. */
void os_start(void) { _set_fmode(_O_BINARY); }

/* ---- memory ------------------------------------------------------------------
   Windows counts all memory that may be used as taken, so 4 GB would be too much to ask for. They are only reserved, and each
   part is asked for when it is first touched. Windows itself can't touch such a part (when it reads a file into it, for example),
   but the game's own memory is there from the start, and heap_alloc() clears what it hands out. */
enum { PART = 1 << 20, FROM_THE_START = 16 << 20 /* HEAP_BASE */ };
static uint8_t *reserved;
static uint64_t reserved_size;

static LONG CALLBACK on_exception(EXCEPTION_POINTERS *e) {
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r->ExceptionInformation[0] > 1) return EXCEPTION_CONTINUE_SEARCH;     /* 0 read, 1 write */
    uint64_t at = (uint64_t)r->ExceptionInformation[1] - (uint64_t)(uintptr_t)reserved;
    if (at >= reserved_size) return EXCEPTION_CONTINUE_SEARCH;
    uint64_t from = at / PART * PART, size = reserved_size - from < PART ? reserved_size - from : PART;
    return VirtualAlloc(reserved + from, size, MEM_COMMIT, PAGE_READWRITE) ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

uint8_t *os_reserve(uint64_t size) {
    reserved = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
    if (!reserved || !VirtualAlloc(reserved, FROM_THE_START, MEM_COMMIT, PAGE_READWRITE)) return NULL;
    reserved_size = size;
    return AddVectoredExceptionHandler(1, on_exception) ? reserved : NULL;
}

/* ---- files -------------------------------------------------------------------- */
static void slashes_turn(char *path) {
    for (; *path; path++) if (*path == '\\') *path = '/';
}

bool os_absolute_path(const char *path, char *out, size_t n) {
    if (!_fullpath(out, path, n)) return false;
    slashes_turn(out);
    return true;
}

bool os_program_folder(char *out, size_t n) {
    DWORD length = GetModuleFileNameA(NULL, out, (DWORD)n);
    if (!length || length >= n) return false;
    slashes_turn(out);
    char *slash = strrchr(out, '/');
    if (slash) *slash = 0;
    return true;
}

int os_scratch_file(void) {
    char folder[MAX_PATH + 1], path[MAX_PATH];
    if (!GetTempPathA(sizeof folder, folder) || !GetTempFileNameA(folder, "omf", 0, path)) return -1;
    return _open(path, _O_RDWR | _O_BINARY | _O_TEMPORARY);
}

/* Sleep() is only as exact as the system's timer (up to 16 ms); SDL uses a better one. */
void os_sleep(uint64_t ns) { SDL_DelayNS(ns); }
