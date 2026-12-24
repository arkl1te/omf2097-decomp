/* What the operating system does: posix.c (Linux) and windows.c. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void os_start(void);                                    /* before anything else */
uint8_t *os_reserve(uint64_t size);                     /* zeroed memory, which only takes room where it is used; NULL if there is none */
bool os_absolute_path(const char *path, char *out, size_t n);
bool os_program_folder(char *out, size_t n);            /* where the executable is */
int os_scratch_file(void);                              /* an empty file that is gone once closed; -1 if there is none */
void os_sleep(uint64_t ns);
