/* random.cpp - the game's random numbers, rewritten from the recompiled code.
 *
 * A 256-byte table from RANDOM.DAT and four byte indices that step by +1, -2, +7 and +3 after
 * each number. Seeding sets the indices from the seed and a call counter (unless a recording is
 * being played back, which must stay deterministic). */
#include "guest.h"
#include "runtime.h"

#define RAND_INDEX(i) U8(g_rand_index + (i))
#define RAND_TABLE(i) U8(g_rand_table + RAND_INDEX(i))

/* A random number in [0, n). */
uint32_t random_below(uint32_t n) {
    ICOUNT(45);
    if (!U8(g_rand_loaded)) {
        int32_t fd = (int32_t)call_guest_cdecl(w_sopen, 3, 0x80f2c /* "random.dat" */, 0x200, 0x180);
        if (fd != -1) {
            call_guest(w_read, (uint32_t)fd, g_rand_table, 0x100, 0);
            call_guest(w_close, (uint32_t)fd, 0, 0, 0);
        } else {
            fatal_error(0x80f42 /* "ERROR random.dat not found\n" */, 0x2F, 0x80f37);
        }
        U8(g_rand_loaded) = 1;
    }
    uint32_t r;
    if ((int32_t)n > 0xFFFF) {
        uint32_t lo = RAND_TABLE(0) ^ RAND_TABLE(1) ^ RAND_TABLE(3);
        r = ((((uint32_t)RAND_TABLE(2) << 8 | lo) * (uint32_t)((int32_t)n >> 8)) >> 16 << 8) ^ RAND_TABLE(2);
    } else if ((int32_t)n > 0xFF) {
        uint32_t hi = RAND_TABLE(2) ^ RAND_TABLE(1) ^ RAND_TABLE(3);
        uint32_t lo = RAND_TABLE(3) ^ RAND_TABLE(1) ^ RAND_TABLE(0);
        r = ((hi << 8 | lo) * n) >> 16;
    } else {
        r = ((uint32_t)(RAND_TABLE(0) ^ RAND_TABLE(1) ^ RAND_TABLE(3)) * n) >> 8;
    }
    RAND_INDEX(1) -= 2;
    RAND_INDEX(0) += 1;
    RAND_INDEX(3) += 3;
    RAND_INDEX(2) += 7;
    return r;
}

void random_seed(uint32_t seed) {
    ICOUNT(43);
    if (U8(g_replay_flags) & 2) return;       /* playing back a recording */
    uint32_t count = ++U32(g_rand_seed_count);
    uint8_t c = (uint8_t)count;
    RAND_INDEX(0) = (uint8_t)((uint8_t)(seed * 3) + c);
    RAND_INDEX(1) = (uint8_t)((seed >> 1) + 3 * c);
    RAND_INDEX(2) = (uint8_t)((seed >> 3) + (count >> 1));
    RAND_INDEX(3) = (uint8_t)((seed >> 5) + (uint8_t)(c << 2));
}

/* Chances that don't repeat, for the ending of a tournament. Not part of the original: the numbers above repeat after 256 of
   them, and where nothing else asks for any or seeds them, what is unlikely may never come or keep coming back. */
bool lasting_chances;
static uint64_t lasting_state;

void lasting_chances_begin(void) {
    lasting_chances = FIXED;
    lasting_state = now_ns();
}
void lasting_chances_end(void) { lasting_chances = false; }

/* A random number in [0, n) (splitmix64). Nothing that recordings or network games depend on may use it. */
uint32_t lasting_below(uint32_t n) {
    uint64_t z = lasting_state += 0x9E3779B97F4A7C15u;
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9u;
    z = (z ^ z >> 27) * 0x94D049BB133111EBu;
    z ^= z >> 31;
    return (uint32_t)((z >> 32) * n >> 32);
}

/* Square root in 8.8 fixed point (of a value with 8 fraction bits), by Newton's method. */
uint32_t fixed_sqrt(int32_t x) {
    ICOUNT(59);
    if (x <= 0) return 0;
    uint32_t b = 1u << (((31 - __builtin_clz((uint32_t)x)) + 8) >> 1 & 31);
    for (;;) {
        int32_t q = (int32_t)(((int64_t)x << 8) / (int32_t)b);
        b = (b + (uint32_t)q) >> 1;
        if ((uint32_t)q - b <= 1) return b;
    }
}
