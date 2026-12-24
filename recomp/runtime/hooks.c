/* Host replacements and wrappers for individual guest functions: symbols marked `hook` in
   tools/recomp/symbols.txt. The generated original is available as guest_NAME. */
#include "runtime.h"
#include "funcs.h"
#include <stdlib.h>
#include <string.h>

/* Called for each frame of the game: this is where the self-test starts, once the game is running, or later with
   OMF_SELFTEST_MS. */
void host_frame(void) {
    static int frames;
    static uint64_t test_at;
    if (!frames) test_at = getenv("OMF_SELFTEST_MS") ? strtoull(getenv("OMF_SELFTEST_MS"), NULL, 10) : 0;
    if (++frames >= 100 && !SELFTEST && !getenv("OMF_SELFTEST_IN") && host_elapsed_ms() >= test_at) selftest_run();
}

/* The original counts the ticks since the last frame and draws another one without any; sleep until there is one. */
void hook_ticks_since_last_frame(void) {
    host_frame();
    guest_ticks_since_last_frame();
    if (AX == 0) idle_until_next_tick();
}

/* ---- memory overruns (OMF_GUARD) ------------------------------------------------------------
   With OMF_GUARD set, every block of the game's malloc is followed by some known bytes. Each frame
   and when a block is freed they and the heap's own header before the block are checked, and what
   was written there is logged. */
#define GUARD_BYTE 0x2B                 /* a value the game's palette tricks would change too */
struct guarded { uint32_t addr, size, from, header; };
static struct guarded *blocks;
static uint32_t block_count, block_room;

static bool guard_on(void) {
    static int on = -1;
    if (on < 0) on = getenv("OMF_GUARD") != NULL && !SELFTEST;
    return on;
}

/* A drawing that leaves the 320x200 frame buffer can miss a short guard: leave 16 rows there. */
static uint32_t guard_size(uint32_t size) { return size >= 64000 ? 16 * 320 : 32; }

static bool guard_check_block(struct guarded *b) {
    uint8_t *g = mem + b->addr + b->size;
    uint32_t n = guard_size(b->size), first = n, last = 0;
    for (uint32_t i = 0; i < n; i++)
        if (g[i] != GUARD_BYTE) {
            if (first == n) first = i;
            last = i;
        }
    if (first < n) {
        logmsg("memory overrun: bytes %u to %u after the block %x of %u bytes from %x", first, last, b->addr, b->size, b->from);
        memset(g, GUARD_BYTE, n);
        return false;
    }
    if (RD32(b->addr - 4) != b->header) {
        logmsg("memory overrun: the header of the block %x of %u bytes from %x", b->addr, b->size, b->from);
        b->header = RD32(b->addr - 4);
        return false;
    }
    return true;
}

void guard_check(void) {
    if (!guard_on()) return;
    for (uint32_t i = 0; i < block_count; i++) guard_check_block(&blocks[i]);
}

static void guard_add(uint32_t addr, uint32_t size, uint32_t from) {
    if (block_count == block_room) {
        block_room = block_room ? 2 * block_room : 1024;
        blocks = realloc(blocks, block_room * sizeof *blocks);
        if (!blocks) abort();
    }
    memset(mem + addr + size, GUARD_BYTE, guard_size(size));
    blocks[block_count++] = (struct guarded){addr, size, from, RD32(addr - 4)};
}

static void guard_remove(uint32_t addr) {
    for (uint32_t i = block_count; i-- > 0;)
        if (blocks[i].addr == addr) {
            guard_check_block(&blocks[i]);
            blocks[i] = blocks[--block_count];
            return;
        }
}

/* The game's malloc: the self-test notes the sizes and can make it fail. */
void w_malloc(void) {
    if (SELFTEST && selftest_malloc_fails(EAX)) {
        EAX = 0;
        RET();
        return;
    }
    if (guard_on() && EAX && EAX < 0x1000000) {
        uint32_t size = EAX, from = RD32(ESP);
        EAX = size + guard_size(size);
        guest_w_malloc();
        if (EAX) guard_add(EAX, size, from);
        return;
    }
    guest_w_malloc();
}

void w_free(void) {
    if (guard_on()) guard_remove(EAX);
    guest_w_free();
}

/* The game's way out, also for QUIT (with an empty text). It exits with code 10 either way, so note real errors in the
   log. */
void host_fatal_error(uint32_t text, uint32_t line, uint32_t file) {
    if (SELFTEST) selftest_fatal(text, line, file);
    if (text && RD8(text)) logmsg("game error: %.200s (%.60s, line %u)", (const char *)mem + text, (const char *)mem + file, line);
}

void hook_fatal_error(void) {
    host_fatal_error(EAX, EDX, EBX);
    guest_fatal_error();
}
