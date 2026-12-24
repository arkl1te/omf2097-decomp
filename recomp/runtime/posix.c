/* The operating system: Linux. See os.h. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#include "os.h"

void os_start(void) {}

uint8_t *os_reserve(uint64_t size) {
    void *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}

bool os_absolute_path(const char *path, char *out, size_t n) {
    char *found = realpath(path, NULL);
    if (!found) return false;
    snprintf(out, n, "%s", found);
    free(found);
    return true;
}

bool os_program_folder(char *out, size_t n) {
    if (!os_absolute_path("/proc/self/exe", out, n)) return false;
    char *slash = strrchr(out, '/');
    if (slash) *slash = 0;
    return true;
}

int os_scratch_file(void) { return memfd_create("omf", 0); }

void os_sleep(uint64_t ns) {
    struct timespec ts = {(time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull)};
    nanosleep(&ts, NULL);
}
