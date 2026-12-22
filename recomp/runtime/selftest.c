/* Differential self-test of hand-written functions that the scripted scenarios never reach.
 *
 * OMF_SELFTEST=ADDR:SPEC runs, once the game is in its frame loop, the generated original and the
 * hand-written replacement of the function at ADDR on the same random inputs, compares what a
 * caller can observe (the declared return width, registers the original preserves, all guest
 * memory but the dead stack, the display palette) and exits with status 0 when every run matched.
 *
 * SPEC lists the arguments in calling order (EAX, EDX, EBX, ECX, then the stack), comma-separated:
 *   pN      pointer to N random bytes (pN..M: bytes 0..M)   zN   pointer to N zero bytes
 *   sN      pointer to a random string of at most N printable characters (with a newline now and then)
 *   iA..B   random integer in [A, B] (decimal or 0x hex)
 *   qN      pointer to a random sprite record of at most N x N pixels, with its data (qN..M:
 *           colours 0..M)
 *   xV      the constant V
 * and, to vary globals rather than pass arguments:
 *   bADDR=A..B   set the byte at ADDR to a random value in [A, B] before each run
 *   dADDR=A..B   the same for a dword
 *   gADDR=N      point the dword at ADDR to N random bytes
 *   rADDR=N      fill the N bytes at ADDR with random bytes (rADDR=N..M: bytes 0..M)
 * and, for the fields of the structure the last pN/zN/gADDR (not @OFF) before them made:
 *   @OFF=N       point the dword at offset OFF to N random bytes (@OFF=N..M: bytes 0..M)
 *   oOFF=A..B    set the byte at offset OFF to a random value in [A, B]
 *   wOFF=A..B    the same for a dword
 *   eOFF=A..B    set the byte at offset OFF of each of the arena's 200 objects (0x44 bytes apart) to
 *                a random value in [A, B]
 *   aOFF=N       point the dword at offset OFF to a random animation script of up to N letters
 * OMF_SELFTEST_N sets the number of runs (default 500), OMF_SELFTEST_SEED the random seed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"
#include "cpu.h"

#define MAX_ARGS 40
#define SCRIPT_LETTER_MAX (6 * 9 + 5)   /* longest letter of a random animation script */
#define STACK_BOTTOM 0x96940u      /* the game's variables end just below, its stack fills the rest up to 0x99bf8 */
#define LOW_SIZE 0x100000u
#define HOST_RETURN 0xFFFD0000u   /* as in src/guest.c */

struct arg { char kind; uint32_t a, b, buf, addr, owner; };   /* owner: buffer that @, o and w write into */

static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) {
    rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}

static int parse_spec(const char *spec, struct arg *args) {
    int n = 0;
    uint32_t owner = 0;
    while (*spec && n < MAX_ARGS) {
        struct arg *g = &args[n++];
        char *end;
        g->kind = *spec++;
        if (strchr("bdgr@owae", g->kind)) {
            g->addr = (uint32_t)strtoul(spec, &end, 0);
            spec = *end == '=' ? end + 1 : end;
        }
        g->a = (uint32_t)strtoll(spec, &end, 0);
        g->b = g->a;
        if (end[0] == '.' && end[1] == '.') g->b = (uint32_t)strtoll(end + 2, &end, 0);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 's' || g->kind == 'g' || g->kind == '@') g->buf = heap_alloc(g->a + 16);
        if (g->kind == 'q') g->buf = heap_alloc(16 + g->a * (g->a * 5 + 4) + 16);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 'g') owner = g->buf;
        if (g->kind == 'a') g->buf = heap_alloc(g->a * SCRIPT_LETTER_MAX + 16);
        g->owner = owner;
        spec = *end == ',' ? end + 1 : end;
    }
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
    case 'p': case 'g': case '@':
        for (uint32_t i = 0; i < g->a; i++) mem[g->buf + i] = (uint8_t)(g->b != g->a ? rnd() % (g->b + 1) : rnd());
        return g->buf;
    case 'z':
        memset(mem + g->buf, 0, g->a);
        return g->buf;
    case 's': {
        uint32_t len = g->a ? rnd() % (g->a + 1) : 0;
        for (uint32_t i = 0; i < len; i++) mem[g->buf + i] = rnd() % 16 ? (uint8_t)(' ' + rnd() % 95) : '\n';
        mem[g->buf + len] = 0;
        return g->buf;
    }
    case 'q':
        make_sprite(g->buf, g->a, g->b != g->a ? g->b + 1 : 256);
        return g->buf;
    case 'a':
        make_script((char *)mem + g->buf, g->a);
        return g->buf;
    case 'r':
        for (uint32_t i = 0; i < g->a; i++) mem[g->addr + i] = (uint8_t)(g->b != g->a ? rnd() % (g->b + 1) : rnd());
        return 0;
    case 'i': case 'b': case 'd': case 'o': case 'w':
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

static void call_fn(guest_fn_t fn) {
    int iflag = cpu.iflag;
    PUSH32(HOST_RETURN);
    shadow_stack[shadow_sp++] = HOST_RETURN;
    poll_counter = 0x7FFFFFFF;          /* no interrupts during the call, */
    cpu.iflag = 0;                      /* also when it polls the retrace port, which checks for them */
    fn();
    shadow_sp--;
    poll_counter = 1;
    cpu.iflag = iflag;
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
    if (!f) {
        fprintf(stderr, "selftest: 0x%x is not a replaced function\n", addr);
        exit(2);
    }
    struct arg args[MAX_ARGS];
    int nargs = parse_spec(spec, args);
    int runs = getenv("OMF_SELFTEST_N") ? atoi(getenv("OMF_SELFTEST_N")) : 500;
    if (getenv("OMF_SELFTEST_SEED")) rng ^= strtoull(getenv("OMF_SELFTEST_SEED"), NULL, 0) * 0x2545F4914F6CDD1Dull;

    uint32_t heap_size = heap_top() - HEAP_BASE;
    uint64_t cost_orig = 0, cost_new = 0;      /* guest instructions counted, callees included */
    uint8_t *low0 = malloc(LOW_SIZE), *heap0 = malloc(heap_size);
    uint8_t *low1 = malloc(LOW_SIZE), *heap1 = malloc(heap_size);
    struct state outer, before, after_orig, after_new;
    save_regs(&outer);
    int failures = 0;

    for (int run = 0; run < runs && failures < 5; run++) {
        load_regs(&outer);
        uint32_t v[MAX_ARGS];
        int n = 0;
        for (int i = 0; i < nargs; i++) {
            uint32_t x = make_arg(&args[i]);
            if (args[i].kind == 'b') mem[args[i].addr] = (uint8_t)x;
            else if (args[i].kind == 'r') continue;
            else if (args[i].kind == 'e')
                for (uint32_t k = 0; k < 200; k++)
                    mem[args[i].owner + args[i].addr + k * 0x44] = (uint8_t)(args[i].a + rnd() % (args[i].b - args[i].a + 1));
            else if (args[i].kind == 'o') mem[args[i].owner + args[i].addr] = (uint8_t)x;
            else if (args[i].kind == 'w' || args[i].kind == '@' || args[i].kind == 'a') memcpy(mem + args[i].owner + args[i].addr, &x, 4);
            else if (args[i].kind == 'd' || args[i].kind == 'g') memcpy(mem + args[i].addr, &x, 4);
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
        uint64_t start = icount;
        call_fn(f->original);
        cost_orig += icount - start;
        if (heap_top() - HEAP_BASE != heap_size) {       /* new DPMI memory can't be taken back for the second call */
            printf("  heap grew in run %d, stopping there\n", run);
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
        call_fn(f->replacement);
        cost_new += icount - start;
        save_regs(&after_new);
        save_palette(pal2);

        int bad = 0;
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
        for (int r = 1; r < 8; r++)
            if (after_orig.r[r] == before.r[r] && after_new.r[r] != before.r[r]) {
                fprintf(stderr, "  run %d: %s not preserved\n", run, names[r]);
                bad = 1;
            }
        int shown = 0;
        uint32_t args_end = before.r[4] + 4 * (uint32_t)(n - in_regs);     /* the callee may change its stack arguments */
        for (uint32_t a = 0; a < LOW_SIZE; a++)
            if (mem[a] != low1[a] && !(a >= stack_lo && a < args_end)) {
                if (shown++ < 4) fprintf(stderr, "  run %d: [%06x] = %02x, expected %02x\n", run, a, mem[a], low1[a]);
                bad = 1;
            }
        for (uint32_t a = 0; a < heap_size; a++)
            if (mem[HEAP_BASE + a] != heap1[a]) {
                if (shown++ < 8) fprintf(stderr, "  run %d: [%08x] = %02x, expected %02x\n", run, HEAP_BASE + a, mem[HEAP_BASE + a], heap1[a]);
                bad = 1;
            }
        if (bad) {
            fprintf(stderr, "  run %d args:", run);
            for (int i = 0; i < n; i++) fprintf(stderr, " 0x%x", v[i]);
            fprintf(stderr, "\n");
            failures++;
        }
    }
    printf("selftest %06x %s: %s\n", addr, f->name, failures ? "MISMATCH" : "MATCH");
    printf("  cost: original %llu, hand-written %llu (%.2fx)\n", (unsigned long long)cost_orig, (unsigned long long)cost_new,
           cost_orig ? (double)cost_new / cost_orig : 0.0);
    fflush(stdout);
    exit(failures ? 1 : 0);
}
