/* Differential self-test of hand-written functions that the scripted scenarios never reach.
 *
 * OMF_SELFTEST=ADDR:SPEC runs, once the game is in its frame loop, the generated original and the
 * hand-written replacement of the function at ADDR on the same random inputs, compares what a
 * caller can observe (the declared return width, registers the original preserves, all guest
 * memory but the dead stack, the display palette, interrupt vectors, and the ports, interrupts and
 * sound driver calls it used, in order) and exits with status 0 when every run matched. A stand-in
 * for the sound driver gives random answers, the same ones to both. A fatal error of the game, or a
 * division by zero, ends the call instead of the program. What the screen shows is compared at each wait for its
 * retrace. Files that a run changes are compared too, and put back.
 *
 * SPEC lists the arguments in calling order (EAX, EDX, EBX, ECX, then the stack), comma-separated:
 *   pN      pointer to N random bytes (pN..M: bytes 0..M)   zN   pointer to N zero bytes
 *   sN      pointer to a random string of at most N printable characters (with a newline now and then)
 *   iA..B   random integer in [A, B] (decimal or 0x hex)
 *   qN      pointer to a random sprite record of at most N x N pixels, with its data (qN..M:
 *           colours 0..M)
 *   xV      the constant V
 *   mADDR   the value of the dword at ADDR (pointers to the game's own objects)
 *   MADDR=A..B   pointer to a random move, A to B, of the robot that the dword at ADDR points to
 *   tTEXT   pointer to TEXT (up to the next comma; ~ stands for a space)
 *   fN      DOS handle of a file of N random bytes (fN..M: bytes 0..M)
 * and, to vary globals rather than pass arguments:
 *   bADDR=A..B   set the byte at ADDR to a random value in [A, B] before each run
 *   dADDR=A..B   the same for a dword
 *   gADDR=N      point the dword at ADDR to N random bytes
 *   hADDR=N      the same, in a block from the game's own malloc, for functions that free it
 *   rADDR=N      fill the N bytes at ADDR with random bytes (rADDR=N..M: bytes 0..M)
 *   TADDR=TEXT   put TEXT at ADDR
 *   PADDR        choose the structure the dword at ADDR points to, for the fields after it
 * and, for the fields of the structure the last pN/zN/gADDR (not @OFF) before them made, or
 * PADDR or MADDR chose:
 *   @OFF=N       point the dword at offset OFF to N random bytes (@OFF=N..M: bytes 0..M)
 *   oOFF=A..B    set the byte at offset OFF to a random value in [A, B]
 *   wOFF=A..B    the same for a dword
 *   eOFF=A..B    set the byte at offset OFF of each of the arena's 200 objects (0x44 bytes apart) to
 *                a random value in [A, B]
 *   OA..B        give most of the arena's objects that belong to a player (bits 0..1 of byte 0x6424, set that
 *                first) a random move, A to B, of the player's robot, and the others none
 *   HOFF=N       like hADDR=N for the dword at offset OFF
 *   aOFF=N       point the dword at offset OFF to a random animation script of up to N letters
 * and, for the whole test:
 *   nN      at most N runs, for slow functions
 *   vN      make sure N bytes of the game's heap are free, for functions that allocate
 *   yN      every Nth allocation or so fails
 *   lN      every Nth file or so can't be opened
 *   j       joysticks that move (else none are connected)
 *   u       put memory back after each run, for functions that destroy what they work on
 *   cA..B   a BIOS clock that starts in [A, B] and moves on by one each time it is read, for
 *           functions that wait (set g_timer_installed to 0 so that the game reads it)
 *   kA..B   the scan code at the keyboard port
 *   RN      first record the start of a fight in LAST.REC, for functions that record or play one (in the Fire
 *           Pit against hidden opponent N, unless that is 0); nobody does anything in it, or with RN..M both robots
 *           do M things at random
 *   AADDR=N..V   every Nth time that clock is read, set the byte at ADDR to V, for what a script, a key
 *           or an interrupt changes in the middle of a call
 *   KN      someone types: about every Nth look at the BIOS keyboard finds a key (KN..0: F9 and F10 too;
 *           KN..1: only 1 to 6, F1, F9, Y, Enter and Escape)
 *   STEXT   with KN: first, exactly every Nth look, these keys, up to the next comma: ! Enter, # Escape, ^ _ < >
 *           arrows, ~ a space, % Backspace, & Delete, * Insert, + F1, . none, to wait. All keys typed but letters,
 *           the random ones too, are then held for a moment, so that they also press the players' buttons; $ is Enter
 *           without that, to end a text, and ] the right arrow held for 400 looks
 *   WNAME=OFFSET:HEX  first write these bytes into the game's file NAME, or a new one; only for a private copy of the game, as
 *           selftest.sh makes
 *   XADDR=N don't compare the N bytes at ADDR, for what the original computes from variables it never
 *           set
 * OMF_SELFTEST_N sets the number of runs (default 500), OMF_SELFTEST_SEED the random seed.
 * OMF_SELFTEST_TRACE=N finds where a long call goes wrong: for a run that doesn't match, all memory is compared at
 * every Nth look at the clock (field c), and the first bytes that differ are shown. Some differences are only a
 * matter of order. N = 100 or so, as this is slow.
 * OMF_SELFTEST_MS=T waits T ms before the test, so that OMF_KEYS can bring the game somewhere first,
 * such as into a fight. The test starts at the next frame of a menu or scene; a fight's loop never
 * gets there, so there give OMF_SELFTEST_IN=ADDR too: the test starts when the game next calls the
 * function at ADDR (with fight_frame_draw, 0x1e5c8, once per frame of a fight).
 */
#define _GNU_SOURCE
#include <setjmp.h>
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "runtime.h"
#include "cpu.h"
#include "funcs.h"

uint32_t call_guest(void (*fn)(void), uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx);   /* src/guest.c */
uint32_t call_guest_cdecl(void (*fn)(void), int nargs, ...);

#ifdef OMF_TRACE
int run_originals;
int keep_mistakes;                    /* see FIXED in src/guest.h */
#else
static int run_originals;             /* no effect: the self-test needs the tracing build */
#endif

#define MAX_ARGS 200
#define SCRIPT_LETTER_MAX (6 * 9 + 5)   /* longest letter of a random animation script */
#define STACK_BOTTOM 0x96940u      /* the game's variables end just below, its stack fills the rest up to 0x99bf8 */
#define LOW_SIZE 0x100000u
#define FLOAT_ROUTINES 0x82598u  /* three pointers the C library sets at its first float operation */
#define HOST_RETURN 0xFFFD0000u   /* as in src/guest.c */

#define LAST_MOVE 0xFFFFFFFFu        /* as an owner: the move the last M chose for this run */
struct arg { char kind; uint32_t a, b, buf, addr, owner; const char *text; };   /* owner: buffer that @, o and w write into */

static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) {
    rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}

/* ---- what a call does outside guest memory ------------------------------------------------- */

int selftest_active;
#define MAX_NOTES 200000
struct note { const char *what; uint32_t a, b; uint64_t hash; };
static struct notes { unsigned n; uint64_t hash; struct note first[MAX_NOTES]; } notes[2];
static struct notes *noting = &notes[0];
static jmp_buf fatal_jump;
static uint32_t clock_start, clock_now, clock_on, answers_start, answers;    /* clock, sound driver */
static int file_fd = -1;             /* the fN file */
static uint32_t file_len;
static uint8_t *file_data;

static uint64_t hash_bytes(uint64_t h, const void *data, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) h = (h ^ ((const uint8_t *)data)[i]) * 1099511628211ull;
    return h;
}

void selftest_note(const char *what, uint32_t a, uint32_t b, const void *data, uint32_t len) {
    struct note e = {what, a, b, hash_bytes(1469598103934665603ull, data, len)};
    uint64_t all[3] = {a, b, e.hash};
    noting->hash = hash_bytes(hash_bytes(noting->hash, what, (uint32_t)strlen(what)), all, sizeof all);
    if (noting->n < MAX_NOTES) noting->first[noting->n] = e;
    noting->n++;
}

/* ---- files a run changes: compared like its other effects, and put back after it --------------------------- */

static struct kept_file { char *path; uint8_t *data; int64_t size; } *kept;      /* size -1: there was none */
static size_t kept_count;

static uint8_t *read_file(const char *path, int64_t *size) {
    int fd = open(path, O_RDONLY);
    *size = -1;
    if (fd < 0) return NULL;
    *size = lseek(fd, 0, SEEK_END);
    uint8_t *data = malloc((size_t)*size + 1);
    if (pread(fd, data, (size_t)*size, 0) != *size) fatal("self-test: reading %s", path);
    close(fd);
    return data;
}

void selftest_keep_file(const char *path) {
    for (size_t i = 0; i < kept_count; i++)
        if (!strcmp(kept[i].path, path)) return;
    kept = realloc(kept, (kept_count + 1) * sizeof *kept);
    struct kept_file *f = &kept[kept_count++];
    f->path = strdup(path);
    f->data = read_file(path, &f->size);
}

static void put_files_back(void) {
    for (size_t i = 0; i < kept_count; i++) {
        struct kept_file *f = &kept[i];
        int64_t size;
        uint8_t *now = read_file(f->path, &size);
        selftest_note("file changed", (uint32_t)size, (uint32_t)strlen(f->path), now, size > 0 ? (uint32_t)size : 0);
        free(now);
        if (f->size < 0) {
            unlink(f->path);
        } else {
            int fd = open(f->path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0 || write(fd, f->data, (size_t)f->size) != f->size) fatal("self-test: writing %s", f->path);
            close(fd);
        }
        free(f->path);
        free(f->data);
    }
    kept_count = 0;
}

static uint32_t malloc_fails, open_fails, joysticks;
static uint8_t axes_moving, axes_stuck;
static uint32_t key_every, key_choices;
static const char *key_script = "", *key_next;
#define KEYS_DOWN 0x8484Cu       /* the game's table of the keys that are held, by scan code */
static uint32_t key_looks, key_down, key_down_for;      /* with a key script: looks so far, the last key, and for how many looks */
#define MAX_CHANGES 40
static struct { uint32_t every, addr, value; } changes[MAX_CHANGES];        /* the A fields */
static uint32_t change_count, clock_reads;
static uint16_t key_waiting;

static uint32_t answer(void) { return answers = answers * 1664525 + 1013904223, answers >> 8; }

/* Every call is noted with the whole parameter block. The answers go where the driver puts them. */
void selftest_masi(uint8_t fn) {
    const uint32_t b = MASI_BLOCK;
    selftest_note("sound driver", fn, 0, mem + b, 0x200);
    uint16_t status = answer() % 8 ? 0 : (uint16_t)(answer() % 20 + 1);
    switch (fn) {
    case 0x02: {                                                                        /* 0 = it's there */
        bool there = answer() % 4;
        WR16(b + 2, there ? 0 : (uint16_t)answer());
        WR16(b + 4, there ? 0 : (uint16_t)answer());
        break;
    }
    case 0x04: WR16(b + 2, answer() % 2 ? 0 : 0xFFFF); break;
    case 0x06: for (uint32_t i = 0; i < 0x2C; i++) WR8(b + 2 + 0x64 + i, (uint8_t)answer()); WR16(b + 2, status); break;
    case 0x08: WR32(b + 4 + 0x2D, HEAP_BASE + answer() % 4096); WR16(b + 2, status); break;    /* where the data is */
    case 0x0A: WR16(b + 2, (uint16_t)(answer() % 2)); break;
    case 0x0F: WR8(b + 2, (uint8_t)answer()); break;
    case 0x13: WR8(b + 4 + 0x50, (uint8_t)answer()); WR16(b + 2, answer() % 8 ? (uint16_t)(answer() % 16) : 0xFFFF); break;
    default: WR16(b + 2, status);
    }
}

/* The network driver: most looks for a packet find one, with a number near the one the game waits for and random data.
   Time passes with each call. */
void selftest_net(uint16_t command) {
    enum { ARGUMENT = 0x0A, RESULT = 0x0C, GONE = 0x34, RECEIVED = 0xA4, TO_SEND = 0x2F2, LENGTH = 2, DATA = 0x0A, PACKET_SIZE = 0x24E, NEXT_NUMBER = 0x91F04, NET_MODE = 0x84385, RESEND = 0xFF };
    const uint32_t b = NET_BLOCK;
    selftest_note("network driver", command, RD16(b + ARGUMENT), mem + b, PACKET_SIZE + TO_SEND);
    WR32(BDA_BASE + 0x6C, RD32(BDA_BASE + 0x6C) + answer() % 8);           /* the BIOS' clock, which the library reads itself */
    if (command != 2) return;
    bool comes = answer() % 4;
    WR16(b + RESULT, !comes);
    if (!comes) {
        if (answer() % 32 == 0) WR8(b + GONE + 1 + answer() % 2, 1);       /* the other player has left */
        return;
    }
    uint32_t length = answer() % 8 ? answer() % 60 : answer() % 0x200;
    for (uint32_t i = 0; i < length; i++) WR8(b + RECEIVED + DATA + i, (uint8_t)answer());
    if (RD8(NET_MODE) == 1) {                           /* the game is going to do what it says: up to four messages it knows */
        static const struct { uint8_t type, size; } messages[] = {{2, 1}, {14, 2}, {16, 0}, {17, 0}, {11, 0}, {21, 3}};
        length = 0;
        for (uint32_t i = answer() % 5; i--;) {
            uint32_t k = answer() % (sizeof messages / sizeof *messages);
            WR8(b + RECEIVED + DATA + length, messages[k].type);
            WR8(b + RECEIVED + DATA + length + 1, (uint8_t)(answer() % 2));
            length += 2u + messages[k].size;
        }
    }
    if (answer() % 16) WR8(b + RECEIVED + DATA + length++, (uint8_t)((RD8(NEXT_NUMBER) + answer() % 8 - 5) & 0x7F));
    if (answer() % 4 == 0) WR8(b + RECEIVED + DATA + length++, RESEND);
    WR16(b + RECEIVED + LENGTH, (uint16_t)length);
}

/* Every other look or so at the screen's status finds it in its retrace, which ends a wait. What it shows then is compared:
   the picture and its colours, without the first rows: a few pixels there can change a frame earlier or later than in the
   original, see the README on g_dirty_cells. */
static unsigned retrace_looks;
bool selftest_retrace(void) {
    if (!(++retrace_looks & 2)) return false;
    enum { FIRST_ROWS = 8 };
    uint64_t h = 1469598103934665603ull, v;
    for (uint32_t i = FIRST_ROWS * 320; i < 64000; i += 8) memcpy(&v, mem + VGA_BASE + i, 8), h = (h ^ v) * 1099511628211ull, h ^= h >> 29;
    uint8_t rgb[3];
    for (int i = 0; i < 256; i++) vga_palette_get(i, &rgb[0], &rgb[1], &rgb[2]), h = (h ^ (rgb[0] << 16 | rgb[1] << 8 | rgb[2])) * 1099511628211ull;
    selftest_note("picture", 0, 0, &h, 8);
    return true;
}

int selftest_malloc_fails(uint32_t size) {
    selftest_note("malloc", size, 0, NULL, 0);
    return malloc_fails && answer() % malloc_fails == 0;
}

int selftest_open_fails(void) { return open_fails && answer() % open_fails == 0; }

/* Four axis bits that each fall some time after the start (or never), and four random buttons. */
uint8_t selftest_joystick(int start) {
    if (!joysticks) return 0xF0;
    if (start) {
        axes_moving = 0x0F;
        axes_stuck = answer() % 8 ? 0 : (uint8_t)(answer() % 16);
        return 0;
    }
    for (int i = 0; i < 4; i++)
        if (answer() % 100 == 0) axes_moving &= (uint8_t)~(1 << i);
    return (uint8_t)(axes_moving | axes_stuck | answer() % 16 << 4);
}

/* The BIOS keyboard: `take` removes the key (and waits for one). Returns 1 with a key, 0 without
   one, -1 when the test doesn't type. */
int selftest_key(int take, uint16_t *key) {
    static const uint16_t keys[] = {0x1C0D, 0x1C0D, 0x011B, 0x4800, 0x5000, 0x4B00, 0x4D00, 0x3B00, 0x4900, 0x5100, 0x3920,
                                    0x1579, 0x314E, 0x1E61, 0x0E08, 0x5300, /* KN..0: */ 0x4300, 0x4400};
    static const uint16_t other_keys[] = {0x0231, 0x0332, 0x0433, 0x0534, 0x0635, 0x0736, 0x4300, 0x1C0D, 0x011B, 0x3B00, 0x1579};
    if (!key_every) return -1;
    if (key_down_for && !--key_down_for) mem[KEYS_DOWN + key_down] = 0;
    uint16_t before = key_waiting;
    bool scripted = *key_next && *key_next != ',', only_typed = false, long_time = false;
    if (!key_waiting && scripted && (take || ++key_looks % key_every == 0)) {
        static const struct { char c; uint16_t key; } named[] = {
            {'!', 0x1C0D}, {'#', 0x011B}, {'^', 0x4800}, {'_', 0x5000}, {'<', 0x4B00}, {'>', 0x4D00}, {'~', 0x3920},
            {'$', 0x1C0D}, {']', 0x4D00}, {'.', 0}, {'%', 0x0E08}, {'&', 0x5300}, {'*', 0x5200}, {'+', 0x3B00},
        };
        char c = *key_next++;
        key_waiting = 0x1E00 | (uint8_t)c;
        for (unsigned i = 0; i < sizeof named / sizeof *named; i++)
            if (named[i].c == c) key_waiting = named[i].key;
        only_typed = c == '$';
        long_time = c == ']';
    }
    if (!key_waiting && !scripted && (take || answer() % key_every == 0)) key_waiting = key_choices ? keys[answer() % key_choices] : other_keys[answer() % (sizeof other_keys / sizeof *other_keys)];
    uint8_t letter = (uint8_t)key_waiting;
    if (*key_script && key_waiting != before && !only_typed && (!letter || letter == '\r' || letter == 0x1B)) {
        if (key_down_for) mem[KEYS_DOWN + key_down] = 0;
        key_down = key_waiting >> 8;
        key_down_for = long_time ? 400 : 4;
        mem[KEYS_DOWN + key_down] = 1;
    }
    *key = key_waiting;
    if (take) key_waiting = 0;
    return *key != 0;
}

/* ---- OMF_SELFTEST_TRACE: where the memory of the two versions first differs ------------------------------- */

#define PAGE 4096u
#define LOW_PAGES (STACK_BOTTOM / PAGE)
static uint32_t trace_every, trace_heap, trace_n, trace_count, trace_max;       /* clock reads, bytes of heap; samples */
static uint32_t *trace_hashes;                                                  /* of the original, per sample and page */
static uint8_t *trace_copy;                                                     /* memory of the other version there */
static enum { TRACE_OFF, TRACE_ORIGINAL, TRACE_NEW, TRACE_SHOW } tracing;
static struct { uint32_t addr, size; } left_out[20];                            /* the X fields */
static uint32_t left_out_count;

/* A page of the game's memory, without what the spec leaves out. */
static const uint8_t *trace_page(uint32_t page) {
    static uint8_t copy[PAGE];
    uint32_t at = page < LOW_PAGES ? page * PAGE : HEAP_BASE + (page - LOW_PAGES) * PAGE;
    const uint8_t *p = mem + at;
    for (uint32_t i = 0; i < left_out_count; i++)
        for (uint32_t a = left_out[i].addr; a < left_out[i].addr + left_out[i].size; a++) {
            if (a - at >= PAGE) continue;
            if (p != copy) p = memcpy(copy, p, PAGE);
            copy[a - at] = 0;
        }
    return p;
}

static uint32_t hash_page(const uint8_t *p) {
    uint64_t h = 1469598103934665603ull, v;
    for (uint32_t i = 0; i < PAGE; i += 8) memcpy(&v, p + i, 8), h = (h ^ v) * 1099511628211ull, h ^= h >> 29;
    return (uint32_t)(h >> 16);
}

/* The object of the game that a heap address is in. */
static const char *whose(uint32_t at) {
    static const struct { const char *name; uint32_t pointer, size; } objects[] = {
        {"robot 1", 0x84970, 0xA294}, {"robot 2", 0x84974, 0xA294}, {"pilot 1", 0x84978, 0x1AC}, {"pilot 2", 0x8497C, 0x1AC},
        {"screen", 0x8E614, 0x991C}, {"frame buffer", 0x8E484, 64000}, {"draw list", 0x8E4D4, 0x483C},
    };
    static char text[60];
    text[0] = 0;
    for (unsigned i = 0; i < sizeof objects / sizeof *objects; i++) {
        uint32_t start = RD32(objects[i].pointer);
        if (start && at - start < objects[i].size) snprintf(text, sizeof text, "  (%s + 0x%x)", objects[i].name, at - start);
    }
    return text;
}

static void trace_show(void) {
    uint32_t pages = LOW_PAGES + trace_heap / PAGE, shown = 0;
    const uint8_t *page = NULL;
    fprintf(stderr, "  at look %u at the clock:\n", trace_n * trace_every);
    for (uint32_t i = 0; i < pages * PAGE && shown < 24; i++) {
        if (i % PAGE == 0) page = trace_page(i / PAGE);
        uint8_t original = page[i % PAGE];
        if (original == trace_copy[i]) continue;
        uint32_t at = i / PAGE < LOW_PAGES ? i : HEAP_BASE + i - LOW_PAGES * PAGE;
        fprintf(stderr, "    [%06x] = %02x, expected %02x%s\n", at, trace_copy[i], original, whose(at));
        shown++;
    }
}

static void trace_sample(void) {
    uint32_t pages = LOW_PAGES + trace_heap / PAGE;
    if (tracing == TRACE_OFF || clock_reads % trace_every) return;
    if (tracing == TRACE_SHOW && clock_reads / trace_every == trace_n) {
        trace_show();
        longjmp(fatal_jump, 4);
    }
    uint32_t n = clock_reads / trace_every;
    if (tracing == TRACE_ORIGINAL) {
        if (n >= trace_max) trace_hashes = realloc(trace_hashes, (size_t)(trace_max = 2 * n + 64) * pages * 4);
        for (uint32_t i = 0; i < pages; i++) trace_hashes[(size_t)n * pages + i] = hash_page(trace_page(i));
        trace_count = n;
    }
    if (tracing != TRACE_NEW || n > trace_count) return;
    for (uint32_t i = 0; i < pages; i++) {
        if (hash_page(trace_page(i)) == trace_hashes[(size_t)n * pages + i]) continue;
        for (uint32_t k = 0; k < pages; k++) memcpy(trace_copy + k * PAGE, trace_page(k), PAGE);
        trace_n = n;
        longjmp(fatal_jump, 3);
    }
}

int selftest_clock(uint32_t *ticks) {
    if (!clock_on) return 0;
    *ticks = clock_now;
    clock_reads++;
    trace_sample();
    for (uint32_t i = 0; i < change_count; i++)
        if (clock_reads % changes[i].every == 0) mem[changes[i].addr] = (uint8_t)changes[i].value;
    if (++clock_now >= 0x1800B0) clock_now = 0;          /* midnight */
    return 1;
}

/* A division by zero ends the call too: random data can cause that. The original stops there with an error,
   hand-written code gets a signal. The two may have come to it at slightly different points, so of such a run
   only that it happened to both is compared. */
static volatile sig_atomic_t divided_by_zero;
void selftest_divide_error(void) {
    divided_by_zero = 1;
    longjmp(fatal_jump, 2);
}
static void on_divide_signal(int sig) {
    if (!SELFTEST) {
        signal(sig, SIG_DFL);
        return;                                  /* happens again, and ends the program */
    }
    selftest_divide_error();
}

/* A call that doesn't come back within a minute: say whose it is and where it is, then give up. */
#define CALL_SECONDS 60
static void on_alarm(int sig) {
    (void)sig;
    static const char *const text[2] = {"  a call of the hand-written function doesn't end\n", "  a call of the original doesn't end\n"};
    void *frames[24];
    const char *t = text[run_originals ? 1 : 0];
    if (write(STDOUT_FILENO, t, strlen(t)) < 0) _exit(3);
    char regs[120];
    int n = snprintf(regs, sizeof regs, "  EAX=%x EBX=%x ECX=%x EDX=%x ESI=%x EDI=%x EBP=%x ESP=%x\n", EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP);
    if (write(STDOUT_FILENO, regs, (size_t)n) < 0) _exit(3);
    backtrace_symbols_fd(frames, backtrace(frames, 24), STDOUT_FILENO);      /* for addr2line -f -e omf-trace */
    _exit(3);
}

static char first_error[200];

void selftest_fatal(uint32_t text, uint32_t line, uint32_t file) {
    if (!first_error[0] && text) snprintf(first_error, sizeof first_error, "%.150s (line %u)", (char *)mem + text, line);
    selftest_note("fatal error", line, 0, mem + text, text ? (uint32_t)strlen((char *)mem + text) : 0);
    selftest_note("  in file", 0, 0, mem + file, file ? (uint32_t)strlen((char *)mem + file) : 0);
    longjmp(fatal_jump, 1);
}

static void show_note(const char *whose, const struct notes *s, unsigned i) {
    if (i < s->n && i < MAX_NOTES)
        fprintf(stderr, "    %s: %s %x %x (data %016llx)\n", whose, s->first[i].what, s->first[i].a, s->first[i].b,
                (unsigned long long)s->first[i].hash);
    else fprintf(stderr, "    %s: nothing more\n", whose);
}

/* Returns whether both sides did the same. */
static int same_notes(int run) {
    if (notes[0].n == notes[1].n && notes[0].hash == notes[1].hash) return 1;
    unsigned i = 0;
    while (i < notes[0].n && i < notes[1].n && i < MAX_NOTES && notes[0].first[i].what == notes[1].first[i].what &&
           notes[0].first[i].a == notes[1].first[i].a && notes[0].first[i].b == notes[1].first[i].b &&
           notes[0].first[i].hash == notes[1].first[i].hash) i++;
    fprintf(stderr, "  run %d: different ports, interrupts or sound calls, from number %u of %u:\n", run, i, notes[0].n);
    show_note("original", &notes[0], i);
    show_note("hand-written", &notes[1], i);
    return 0;
}

/* ---- arguments ------------------------------------------------------------------------------ */

/* Opened by the game's C library, which refuses handles it doesn't know. */
static uint32_t open_file(void) {
    static const char name[] = "SELFTEST.TMP";
    char path[1400];
    host_path(name, path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f) fatal("self-test file");
    fclose(f);
    uint32_t guest_name = heap_alloc(sizeof name);
    memcpy(mem + guest_name, name, sizeof name);
    uint32_t handle = call_guest_cdecl(w_sopen, 2, guest_name, 0x202 /* O_RDWR | O_BINARY */);
    file_fd = dos_host_file((int)handle);
    if (file_fd < 0) fatal("self-test file");
    return handle;
}

static void make_recording(uint8_t hidden, uint32_t inputs) {
    enum { CREATE = 0x2b484, HIDDEN_OPPONENT = 0x847e3, ARENA = 0x8e5d5, FIRE_PIT = 3 };
    static const char name[] = "LAST.REC";
    static const uint8_t never[64] = {0xFF, 0xFF, 0xFF, 0xFF};      /* the time of a message, then its type and data */
    guest_fn_t create = NULL;
    for (unsigned i = 0; i < replaced_fn_count; i++)
        if (replaced_fns[i].addr == CREATE) create = replaced_fns[i].original;
    uint32_t recorder = heap_alloc(8), guest_name = heap_alloc(sizeof name);
    memcpy(mem + guest_name, name, sizeof name);
    uint8_t opponent = mem[HIDDEN_OPPONENT], arena = mem[ARENA];
    mem[HIDDEN_OPPONENT] = hidden;
    if (hidden) mem[ARENA] = FIRE_PIT;
    call_guest(create, recorder, guest_name, 0, 0);
    mem[HIDDEN_OPPONENT] = opponent;
    mem[ARENA] = arena;
    int handle = (int)RD32(recorder + 4);
    for (uint32_t time = 60; inputs--;) {
        enum { INPUT = 2, PLAYERS = 2, DIRECTIONS = 9, BUTTONS = 4 };                           /* a direction and buttons */
        time += rnd() % 12;
        uint8_t message[7] = {(uint8_t)time, (uint8_t)(time >> 8), 0, 0, INPUT, (uint8_t)(rnd() % PLAYERS), (uint8_t)(rnd() % DIRECTIONS << 4 | rnd() % BUTTONS)};
        if (write(dos_host_file(handle), message, sizeof message) != sizeof message) fatal("self-test recording");
    }
    if (write(dos_host_file(handle), never, sizeof never) != sizeof never) fatal("self-test recording");
    call_guest(w_close, (uint32_t)handle, 0, 0, 0);
}

static void patch_file(const char *text, uint32_t len) {
    char name[80], path[1024], *hex;
    uint32_t n = (uint32_t)strcspn(text, "=");
    if (n >= len || n >= sizeof name) fatal("self-test: bad W field");
    snprintf(name, sizeof name, "%.*s", (int)n, text);
    host_path(name, path, sizeof path);
    long at = strtol(text + n + 1, &hex, 0);
    int fd = open(path, O_WRONLY | O_CREAT, 0644);
    for (hex++; fd >= 0 && hex + 1 < text + len; hex += 2, at++) {
        unsigned byte;
        if (sscanf(hex, "%2x", &byte) != 1 || pwrite(fd, &(uint8_t){(uint8_t)byte}, 1, at) != 1) fatal("self-test: bad W field");
    }
    if (fd < 0) fatal("self-test: no file %s", name);
    close(fd);
}

static int parse_spec(const char *spec, struct arg *args) {
    int n = 0;
    uint32_t owner = 0;
    while (*spec && n < MAX_ARGS) {
        struct arg *g = &args[n++];
        char *end;
        g->kind = *spec++;
        if (strchr("bdghHr@owaeTXPMA", g->kind)) {
            g->addr = (uint32_t)strtoul(spec, &end, 0);
            spec = *end == '=' ? end + 1 : end;
        }
        if (g->kind == 't' || g->kind == 'T' || g->kind == 'S' || g->kind == 'W') {
            g->a = (uint32_t)strcspn(spec, ",");
            g->text = spec;
            g->buf = g->kind == 't' ? heap_alloc(g->a + 16) : g->addr;
            if (g->kind == 'S') key_script = spec;
            if (g->kind == 'W') patch_file(spec, g->a);
            spec += g->a + (spec[g->a] == ',');
            continue;
        }
        g->a = (uint32_t)strtoll(spec, &end, 0);
        g->b = g->a;
        if (end[0] == '.' && end[1] == '.') g->b = (uint32_t)strtoll(end + 2, &end, 0);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 's' || g->kind == 'g' || g->kind == '@') g->buf = heap_alloc(g->a + 16);
        if (g->kind == 'f') {
            file_len = g->a;
            file_data = malloc(file_len + 1);
            g->buf = open_file();
        }
        if (g->kind == 'q') g->buf = heap_alloc(16 + g->a * (g->a * 5 + 4) + 16);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 'g') owner = g->buf;
        if (g->kind == 'P') owner = RD32(g->addr);
        if (g->kind == 'M') owner = LAST_MOVE;
        if (g->kind == 'a') g->buf = heap_alloc(g->a * SCRIPT_LETTER_MAX + 16);
        g->owner = owner;
        if (*end && *end != ',') fatal("self-test: can't read field %d of the spec, before \"%.20s\" (addresses and offsets in hex need 0x)", n, end);
        spec = *end == ',' ? end + 1 : end;
    }
    if (*spec) fatal("self-test: more than %d fields", MAX_ARGS);
    return n;
}

/* Animation script: letters, each preceded by up to 6 tags and followed by a duration. */
static char pick(const char *from) { return from[rnd() % strlen(from)]; }
static void make_script(char *s, uint32_t letters) {
    /* the tags that take a second letter, with the ones they know */
    static const char *const groups[] = {
        "aabcdefgilmorstwx", "babcdefghijklmnopppprstuwxyz12", "cfglpwxy", "jfghjlmnpz", "macdgimnooprrsuuxy",
        "oxy", "pabcdehpstttt", "sabcdeflmmpw", "uabcdefghjlnrsz", "zghjlmpz", "vs"};
    for (uint32_t n = rnd() % letters + 1; n; n--) {
        for (uint32_t tags = rnd() % 7; tags; tags--) {
            char c, c2 = 0;
            if (rnd() % 4) {
                const char *g = groups[rnd() % (sizeof groups / sizeof *groups)];
                *s++ = c = g[0];
                *s++ = c2 = rnd() % 16 ? pick(g + 1) : (char)('a' + rnd() % 26);
                const char *third = c == 'b' && c2 == 'p' ? "bdfnopst" : c == 'p' && c2 == 't' ? "dpr" : c == 's' && c2 == 'm' ? "fo"
                                  : c == 'm' && c2 == 'r' ? "xy" : c == 'v' ? "xy" : c == 'j' && c2 == 'f' ? "2g" : NULL;
                if (third) *s++ = pick(third);
            } else {
                *s++ = c = pick("defghiklnqrtvwxyxyxy");
                if ((c == 'x' || c == 'y') && rnd() % 2) *s++ = pick("=+-");
            }
            if (rnd() % 4) s += sprintf(s, "%d", rnd() % 4 ? (int)(rnd() % 100) : (int)(rnd() % 1200) - 100);
        }
        s += sprintf(s, "%c%d", 'A' + (int)(rnd() % 26), (int)(rnd() % 30) + 1);
        if (n > 1) *s++ = '-';
    }
    *s = 0;
}

/* Sprite record (see src/structs.h) and its data: 16-bit codes, operation in the low two bits. */
static void make_sprite(uint32_t at, uint32_t max, uint32_t colors) {
    uint32_t w = rnd() % max + 1, h = rnd() % max + 1, data = at + 16, n = 0;
#define PUT16(a, v) (mem[a] = (uint8_t)(v), mem[(a) + 1] = (uint8_t)((v) >> 8))
    for (uint32_t row = 0; row < h; row++) {
        if (rnd() % 8 == 0) continue;
        PUT16(data + n, row << 2 | 2), n += 2;
        for (uint32_t x = rnd() % 4 ? 0 : rnd() % w; x < w;) {
            uint32_t run = rnd() % (w - x) + 1;
            PUT16(data + n, x << 2), n += 2;
            PUT16(data + n, run << 2 | 1), n += 2;
            for (uint32_t i = 0; i < run; i++) mem[data + n++] = (uint8_t)(rnd() % colors);
            x += run + rnd() % 8;
        }
    }
    if (rnd() % 2) PUT16(data + n, 3), n += 2;
    for (int i = 0; i < 4; i++) mem[at + i] = (uint8_t)(data >> 8 * i);
    PUT16(at + 4, n);
    PUT16(at + 6, rnd() % 40 - 20);
    PUT16(at + 8, rnd() % 40 - 20);
    PUT16(at + 10, w);
    PUT16(at + 12, h);
    PUT16(at + 14, 0);
#undef PUT16
}

static uint32_t make_arg(struct arg *g) {
    switch (g->kind) {
    case 'h': case 'H':
        g->buf = call_guest(w_malloc, g->a, 0, 0, 0);
        /* fallthrough */
    case 'p': case 'g': case '@':
        for (uint32_t i = 0; i < g->a; i++) mem[g->buf + i] = (uint8_t)(g->b != g->a ? rnd() % (g->b + 1) : rnd());
        return g->buf;
    case 'f':
        for (uint32_t i = 0; i < g->a; i++) file_data[i] = (uint8_t)(g->b != g->a ? rnd() % (g->b + 1) : rnd());
        return g->buf;
    case 'm':
        return RD32(g->a);
    case 'M':
        return RD32(g->addr) + 0x970 + (g->a + rnd() % (g->b - g->a + 1)) * 0x230;
    case 'z':
        memset(mem + g->buf, 0, g->a);
        return g->buf;
    case 's': {
        uint32_t len = g->a ? rnd() % (g->a + 1) : 0;
        for (uint32_t i = 0; i < len; i++) mem[g->buf + i] = rnd() % 16 ? (uint8_t)(' ' + rnd() % 95) : '\n';
        mem[g->buf + len] = 0;
        return g->buf;
    }
    case 't': case 'T':
        for (uint32_t i = 0; i < g->a; i++) mem[g->buf + i] = g->text[i] == '~' ? ' ' : (uint8_t)g->text[i];
        mem[g->buf + g->a] = 0;
        return g->buf;
    case 'q':
        make_sprite(g->buf, g->a, g->b != g->a ? g->b + 1 : 256);
        return g->buf;
    case 'a':
        make_script((char *)mem + g->buf, g->a);
        return g->buf;
    case 'r':
        for (uint32_t i = 0; i < g->a; i++) mem[g->addr + i] = (uint8_t)(g->b != g->a ? rnd() % (g->b + 1) : rnd());
        return 0;
    case 'i': case 'c': case 'k': case 'b': case 'd': case 'o': case 'w':
        return g->a + (g->b - g->a + 1 ? rnd() % (g->b - g->a + 1) : rnd());
    default:
        return g->a;
    }
}

struct state { uint32_t r[8]; };     /* EAX ECX EDX EBX ESP EBP ESI EDI */
static void save_regs(struct state *s) {
    s->r[0] = EAX, s->r[1] = ECX, s->r[2] = EDX, s->r[3] = EBX, s->r[4] = ESP, s->r[5] = EBP, s->r[6] = ESI, s->r[7] = EDI;
}
static void load_regs(const struct state *s) {
    EAX = s->r[0], ECX = s->r[1], EDX = s->r[2], EBX = s->r[3], ESP = s->r[4], EBP = s->r[5], ESI = s->r[6], EDI = s->r[7];
}

/* The palette the display hardware holds: not in guest memory, so compared separately. */
static void save_palette(uint8_t pal[256][3]) {
    for (int i = 0; i < 256; i++) vga_palette_get(i, &pal[i][0], &pal[i][1], &pal[i][2]);
}
static void load_palette(uint8_t pal[256][3]) {
    for (int i = 0; i < 256; i++) vga_palette_set(i, pal[i][0], pal[i][1], pal[i][2]);
}

/* Returns the flags a caller could care about (interrupts allowed, direction), or a negative number after
   an error, which leaves no registers to compare. */
static int call_fn(guest_fn_t fn, int side, int interrupt) {
    int iflag = cpu.iflag, shadow = shadow_sp, flags;
    noting = &notes[side];
    noting->n = 0;
    noting->hash = 1469598103934665603ull;
    clock_now = clock_start;
    clock_reads = 0;
    answers = answers_start;
    key_waiting = 0;
    key_next = key_script;
    key_looks = key_down_for = 0;
    axes_moving = axes_stuck = 0;
    retrace_looks = 0;
    if (file_fd >= 0) {
        if (ftruncate(file_fd, 0) || pwrite(file_fd, file_data, file_len, 0) != (ssize_t)file_len) fatal("self-test file");
        lseek(file_fd, 0, SEEK_SET);
    }
    uint32_t open_files = dos_open_files();
    io_out8(0x61, 0);                   /* the PC speaker is off */
    selftest_active = 1;
    if (interrupt) {
        PUSH32(get_eflags());
        PUSH32(cpu.cs);
    }
    PUSH32(HOST_RETURN);
    shadow_stack[shadow_sp++] = HOST_RETURN;
    poll_counter = 0x7FFFFFFF;          /* no interrupts during the call, */
    cpu.iflag = 0;                      /* also when it polls the retrace port, which checks for them */
    signal(SIGALRM, on_alarm);
    alarm(CALL_SECONDS);
    int ended = setjmp(fatal_jump);
    if (!ended) {
        fn();
        flags = cpu.iflag << 1 | cpu.df;
    } else flags = -ended;                       /* -1 after a fatal error, -2 after a division by zero */
    alarm(0);
    selftest_active = 0;
    run_originals = 0;
    shadow_sp = shadow;
    poll_counter = 1;
    cpu.iflag = iflag;
    cpu.df = 0;
    if (dos_open_files() != open_files) {
        selftest_note("left files open", dos_open_files(), 0, NULL, 0);
        dos_close_others(open_files);
    }
    put_files_back();
    if (file_fd >= 0) {
        off_t position = lseek(file_fd, 0, SEEK_CUR), size = lseek(file_fd, 0, SEEK_END);
        uint8_t *now = malloc((size_t)size + 1);
        if (pread(file_fd, now, (size_t)size, 0) != size) fatal("self-test file");
        selftest_note("file afterwards", (uint32_t)position, (uint32_t)size, now, (uint32_t)size);
        free(now);
    }
    return flags;
}

static int ascending(const void *a, const void *b) {
    int32_t x = *(const int32_t *)a, y = *(const int32_t *)b;
    return (x > y) - (x < y);
}

/* called on every function entry of the tracing build */
void selftest_enter(uint32_t addr) {
    static uint32_t in;
    static uint64_t at;
    static int known;
    if (!known) {
        const char *a = getenv("OMF_SELFTEST_IN"), *ms = getenv("OMF_SELFTEST_MS");
        known = 1;
        if (a) in = (uint32_t)strtoul(a, NULL, 16);
        if (ms) at = strtoull(ms, NULL, 10);
    }
    if (in && addr == in && !SELFTEST && host_elapsed_ms() >= at) selftest_run();
}

void selftest_run(void) {
    static int done;
    const char *spec = getenv("OMF_SELFTEST");
    if (done || !spec) return;
    done = 1;
    uint32_t addr = (uint32_t)strtoul(spec, (char **)&spec, 16);
    if (*spec == ':') spec++;
    const struct replaced_fn *f = NULL;
    for (unsigned i = 0; i < replaced_fn_count; i++)
        if (replaced_fns[i].addr == addr) f = &replaced_fns[i];
    int interrupt = 0;
    for (unsigned i = 0; !f && replaced_isrs[i].addr; i++)
        if (replaced_isrs[i].addr == addr) f = &replaced_isrs[i], interrupt = 1;
    if (!f) {
        fprintf(stderr, "selftest: 0x%x is not a replaced function\n", addr);
        exit(2);
    }
    struct arg args[MAX_ARGS];
    int nargs = parse_spec(spec, args);
    int undo = 0, keys = 0, errors = 0, divisions = 0;
    sigaction(SIGFPE, &(struct sigaction){.sa_handler = on_divide_signal, .sa_flags = SA_NODEFER}, NULL);
    int runs = getenv("OMF_SELFTEST_N") ? atoi(getenv("OMF_SELFTEST_N")) : 500;
    for (int i = 0; i < nargs; i++) {
        if (args[i].kind == 'n' && (uint32_t)runs > args[i].a) runs = (int)args[i].a;
        if (args[i].kind == 'u') undo = 1;
        if (args[i].kind == 'y') malloc_fails = args[i].a;
        if (args[i].kind == 'l') open_fails = args[i].a;
        if (args[i].kind == 'j') joysticks = 1;
        if (args[i].kind == 'K') key_every = args[i].a, key_choices = args[i].b == args[i].a ? 16 : args[i].b == 1 ? 0 : 18;
        if (args[i].kind == 'R') make_recording((uint8_t)args[i].a, args[i].b > args[i].a ? args[i].b : 0);
        if (args[i].kind == 'X' && left_out_count < 20) left_out[left_out_count].addr = args[i].addr, left_out[left_out_count++].size = args[i].a;
        if (args[i].kind == 'A') {
            if (change_count == MAX_CHANGES || !args[i].a) fatal("self-test: bad A field");
            changes[change_count].every = args[i].a;
            changes[change_count].addr = args[i].addr;
            changes[change_count++].value = args[i].b;
        }
        if (args[i].kind == 'v') {
            uint32_t block = call_guest(w_malloc, args[i].a, 0, 0, 0);
            if (block) call_guest(w_free, block, 0, 0, 0);
        }
    }
    printf("test begins\n");             /* so that a hang can be told from a game that never got here */
    fflush(stdout);
    if (getenv("OMF_SELFTEST_SEED")) rng ^= strtoull(getenv("OMF_SELFTEST_SEED"), NULL, 0) * 0x2545F4914F6CDD1Dull;

    uint32_t heap_size = heap_top() - HEAP_BASE;
    uint64_t cost_orig = 0, cost_new = 0;      /* guest instructions counted, callees included */
    uint8_t *low0 = malloc(LOW_SIZE), *heap0 = malloc(heap_size);
    uint8_t *low1 = malloc(LOW_SIZE), *heap1 = malloc(heap_size);
    uint8_t *low_start = malloc(LOW_SIZE), *heap_start = malloc(heap_size);       /* for u */
    struct state outer, before, after_orig, after_new;
    save_regs(&outer);
    if (undo) {
        memcpy(low_start, mem, LOW_SIZE);
        memcpy(heap_start, mem + HEAP_BASE, heap_size);
    }
    if (getenv("OMF_SELFTEST_TRACE")) trace_every = (uint32_t)atoi(getenv("OMF_SELFTEST_TRACE"));
    int failures = 0, judged = 0;
    int32_t *missing = calloc((size_t)runs + 1, sizeof *missing);      /* instructions not counted, per run */
    lines_reset();

    for (int run = 0; run < runs && failures < 5; run++) {
        load_regs(&outer);
        uint32_t v[MAX_ARGS];
        int n = 0;
        uint8_t key = 0;
        uint32_t move = 0;
        answers_start = rnd();
        for (int i = 0; i < nargs; i++) {
            uint32_t x = make_arg(&args[i]), owner = args[i].owner == LAST_MOVE ? move : args[i].owner;
            if (args[i].kind == 'M') move = x;
            if (args[i].kind == 'b') mem[args[i].addr] = (uint8_t)x;
            else if (strchr("rnuvyljTKSWXPAR", args[i].kind)) continue;
            else if (args[i].kind == 'c') clock_on = 1, clock_start = x;
            else if (args[i].kind == 'k') keys = 1, key = (uint8_t)x;
            else if (args[i].kind == 'e')
                for (uint32_t k = 0; k < 200; k++)
                    mem[owner + args[i].addr + k * 0x44] = (uint8_t)(args[i].a + rnd() % (args[i].b - args[i].a + 1));
            else if (args[i].kind == 'O')
                for (uint32_t k = 0; k < 200; k++) {
                    uint32_t player = mem[owner + 0x6424 + k * 0x44] & 3, m = 0;
                    if ((player == 1 || player == 2) && rnd() % 8)
                        m = RD32(0x84970 + 4 * (player - 1)) + 0x970 + (args[i].a + rnd() % (args[i].b - args[i].a + 1)) * 0x230;
                    memcpy(mem + owner + 0x6430 + k * 0x44, &m, 4);
                }
            else if (args[i].kind == 'o') mem[owner + args[i].addr] = (uint8_t)x;
            else if (args[i].kind == 'w' || args[i].kind == '@' || args[i].kind == 'H' || args[i].kind == 'a') memcpy(mem + owner + args[i].addr, &x, 4);
            else if (args[i].kind == 'd' || args[i].kind == 'g' || args[i].kind == 'h') memcpy(mem + args[i].addr, &x, 4);
            else v[n++] = x;
        }
        int in_regs = f->stack_only ? 0 : n < 4 ? n : 4;
        for (int i = n - 1; i >= in_regs; i--) PUSH32(v[i]);
        EAX = in_regs > 0 ? v[0] : rnd();
        EDX = in_regs > 1 ? v[1] : rnd();
        EBX = in_regs > 2 ? v[2] : rnd();
        ECX = in_regs > 3 ? v[3] : rnd();
        ESI = rnd(), EDI = rnd(), EBP = rnd();
        save_regs(&before);
        uint32_t stack_lo = STACK_BOTTOM;             /* from here to ESP: dead after the call */
        memset(mem + stack_lo, 0, before.r[4] - stack_lo);      /* the original's uninitialised locals */
        memcpy(low0, mem, LOW_SIZE);
        memcpy(heap0, mem + HEAP_BASE, heap_size);

        uint8_t pal0[256][3], pal1[256][3], pal2[256][3];
        for (int i = 0; i < 256; i++) pal0[i][0] = (uint8_t)(rnd() & 63), pal0[i][1] = (uint8_t)(rnd() & 63), pal0[i][2] = (uint8_t)(rnd() & 63);
        load_palette(pal0);
        uint64_t start = icount, heap_state = heap_changes();
        uint32_t vec0[256], vec1[256];
        uint16_t sel0[256], sel1[256];
        memcpy(vec0, pm_vec, sizeof vec0), memcpy(sel0, pm_vec_sel, sizeof sel0);
        if (keys) kbd_set_data(key);
        run_originals = 1;
        int flags_orig = call_fn(f->original, 0, interrupt);
        memcpy(vec1, pm_vec, sizeof vec1), memcpy(sel1, pm_vec_sel, sizeof sel1);
        memcpy(pm_vec, vec0, sizeof vec0), memcpy(pm_vec_sel, sel0, sizeof sel0);
        int32_t uncounted = (int32_t)(icount - start);
        cost_orig += icount - start;
        if (heap_changes() != heap_state) {              /* DPMI memory changes can't be undone for the second call */
            printf("  DPMI memory changed in run %d, stopping there\n", run);
            if (run < 3) failures = 1;                   /* too few runs to judge */
            break;
        }
        save_regs(&after_orig);
        save_palette(pal1);
        load_palette(pal0);
        memcpy(low1, mem, LOW_SIZE);
        memcpy(heap1, mem + HEAP_BASE, heap_size);

        memcpy(mem, low0, LOW_SIZE);
        memcpy(mem + HEAP_BASE, heap0, heap_size);
        load_regs(&before);
        start = icount;
        if (keys) kbd_set_data(key);
        int flags_new = call_fn(f->replacement, 1, interrupt);
        cost_new += icount - start;
        missing[run] = uncounted - (int32_t)(icount - start);
        judged = run + 1;
        save_regs(&after_new);
        save_palette(pal2);

        if (flags_orig == -2 && flags_new == -2) {
            divisions++;
            if (undo) {
                memcpy(mem, low_start, LOW_SIZE);
                memcpy(mem + HEAP_BASE, heap_start, heap_size);
            }
            continue;
        }
        int bad = !same_notes(run);
        if (memcmp(vec1, pm_vec, sizeof vec1) || memcmp(sel1, pm_vec_sel, sizeof sel1)) {
            fprintf(stderr, "  run %d: different interrupt vectors\n", run);
            bad = 1;
        }
        memcpy(pm_vec, vec0, sizeof vec0), memcpy(pm_vec_sel, sel0, sizeof sel0);
        if (flags_orig != flags_new) {
            fprintf(stderr, "  run %d: flags %d, expected %d\n", run, flags_new, flags_orig);
            bad = 1;
        }
        if (flags_orig < 0) {                 /* no registers to compare */
            errors++;
            after_orig = after_new = before;
        }
        if (memcmp(pal1, pal2, sizeof pal1)) {
            fprintf(stderr, "  run %d: different display palette\n", run);
            bad = 1;
        }
        uint32_t mask = f->ret_bits >= 32 ? 0xFFFFFFFFu : (1u << f->ret_bits) - 1;
        if ((after_orig.r[0] & mask) != (after_new.r[0] & mask)) {
            fprintf(stderr, "  run %d: return 0x%x, expected 0x%x\n", run, after_new.r[0] & mask, after_orig.r[0] & mask);
            bad = 1;
        }
        static const char *names[8] = {"EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI"};
        for (int r = interrupt ? 0 : 1; r < 8; r++)
            if (after_orig.r[r] == before.r[r] && after_new.r[r] != before.r[r]) {
                fprintf(stderr, "  run %d: %s not preserved\n", run, names[r]);
                bad = 1;
            }
        for (int i = 0; i < nargs; i++)
            if (args[i].kind == 'X') {
                uint32_t at = args[i].addr, size = args[i].a;
                if (at + size <= LOW_SIZE) memcpy(low1 + at, mem + at, size);
                else if (at >= HEAP_BASE && at + size <= HEAP_BASE + heap_size) memcpy(heap1 + (at - HEAP_BASE), mem + at, size);
            }
        int shown = 0;
        uint32_t args_end = before.r[4] + 4 * (uint32_t)(n - in_regs);     /* the callee may change its stack arguments */
        for (uint32_t a = 0; a < LOW_SIZE; a++)
            if (mem[a] != low1[a] && !(a >= stack_lo && a < args_end) && a - FLOAT_ROUTINES >= 12) {
                if (shown++ < 4) fprintf(stderr, "  run %d: [%06x] = %02x, expected %02x\n", run, a, mem[a], low1[a]);
                bad = 1;
            }
        for (uint32_t a = 0; a < heap_size; a++)
            if (mem[HEAP_BASE + a] != heap1[a]) {
                if (shown++ < 8) fprintf(stderr, "  run %d: [%08x] = %02x, expected %02x\n", run, HEAP_BASE + a, mem[HEAP_BASE + a], heap1[a]);
                bad = 1;
            }
        if (bad && trace_every && clock_on) {
            guest_fn_t functions[] = {f->original, f->replacement, f->original};
            trace_heap = heap_size / PAGE * PAGE;
            trace_copy = realloc(trace_copy, LOW_PAGES * PAGE + trace_heap);
            trace_n = trace_count = 0;
            for (int pass = 0; pass < 3 && (pass < 2 || trace_n); pass++) {     /* the original, the other, then up to there */
                memcpy(mem, low0, LOW_SIZE);
                memcpy(mem + HEAP_BASE, heap0, heap_size);
                load_regs(&before);
                load_palette(pal0);
                run_originals = pass != 1;
                tracing = pass == 0 ? TRACE_ORIGINAL : pass == 1 ? TRACE_NEW : TRACE_SHOW;
                call_fn(functions[pass], pass == 1, interrupt);
                tracing = TRACE_OFF;
            }
        }
        if (bad) {
            fprintf(stderr, "  run %d args:", run);
            for (int i = 0; i < n; i++) fprintf(stderr, " 0x%x", v[i]);
            fprintf(stderr, "\n");
            failures++;
        }
        if (undo) {
            memcpy(mem, low_start, LOW_SIZE);
            memcpy(mem + HEAP_BASE, heap_start, heap_size);
        }
    }
    lines_dump();
    if (divisions) printf("  %d runs ended in a division by zero, on both sides\n", divisions);
    if (errors) printf("  %d runs ended in a fatal error of the game, the first: %s\n", errors, first_error);
    printf("selftest %06x %s: %s\n", addr, f->name, failures ? "MISMATCH" : "MATCH");
    printf("  cost: original %llu, hand-written %llu (%.2fx)\n", (unsigned long long)cost_orig, (unsigned long long)cost_new,
           cost_orig ? (double)cost_new / cost_orig : 0.0);
    qsort(missing, (size_t)judged, sizeof *missing, ascending);
    if (judged)
        printf("  not counted per call: least %d, 10%% %d, half %d, 90%% %d, most %d\n", missing[0], missing[judged / 10],
               missing[judged / 2], missing[judged * 9 / 10], missing[judged - 1]);
    fflush(stdout);
    exit(failures ? 1 : 0);
}
