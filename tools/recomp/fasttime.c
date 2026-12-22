/* LD_PRELOAD library for soak.py: runs a program's clocks FASTTIME times faster and shortens its
   sleeps to match, sound playback included. */
#define _GNU_SOURCE
#include <stdlib.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define SECOND 1000000000LL
static struct timespec base[2];             /* when it started: monotonic and time of day */
static long long factor = 1;

__attribute__((constructor)) static void start(void) {
    if (getenv("FASTTIME")) factor = atoll(getenv("FASTTIME"));
    if (factor < 1) factor = 1;
    syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &base[0]);
    syscall(SYS_clock_gettime, CLOCK_REALTIME, &base[1]);
}

int clock_gettime(clockid_t id, struct timespec *ts) {
    if (id != CLOCK_MONOTONIC && id != CLOCK_MONOTONIC_RAW && id != CLOCK_REALTIME)
        return (int)syscall(SYS_clock_gettime, id, ts);
    const struct timespec *b = &base[id == CLOCK_REALTIME];
    int r = (int)syscall(SYS_clock_gettime, id == CLOCK_REALTIME ? id : CLOCK_MONOTONIC, ts);
    long long t = ((ts->tv_sec - b->tv_sec) * SECOND + ts->tv_nsec - b->tv_nsec) * factor + b->tv_nsec;
    ts->tv_sec = b->tv_sec + t / SECOND;
    ts->tv_nsec = t % SECOND;
    return r;
}

int nanosleep(const struct timespec *wait, struct timespec *left) {
    long long t = (wait->tv_sec * SECOND + wait->tv_nsec) / factor;
    struct timespec scaled = {t / SECOND, t % SECOND};
    return (int)syscall(SYS_nanosleep, &scaled, left);
}

/* Only relative sleeps (what SDL uses) are shortened. */
int clock_nanosleep(clockid_t id, int flags, const struct timespec *wait, struct timespec *left) {
    if (flags & TIMER_ABSTIME) return (int)syscall(SYS_clock_nanosleep, id, flags, wait, left);
    return nanosleep(wait, left);
}
