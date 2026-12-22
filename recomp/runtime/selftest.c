/* Differential self-test of hand-written functions that the scripted scenarios never reach.
 *
 * OMF_SELFTEST=ADDR:SPEC runs, once the game is in its frame loop, the generated original and the
 * hand-written replacement of the function at ADDR on the same random inputs, compares what a
 * caller can observe (the declared return width, registers the original preserves, all guest
 * memory but the dead stack) and exits with status 0 when every run matched.
 *
 * SPEC lists the arguments in calling order (EAX, EDX, EBX, ECX, then the stack), comma-separated:
 *   pN      pointer to N random bytes (pN..M: bytes 0..M)   zN   pointer to N zero bytes
 *   sN      pointer to a random string of at most N printable characters (with a newline now and then)
 *   iA..B   random integer in [A, B] (decimal or 0x hex)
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
 * OMF_SELFTEST_N sets the number of runs (default 500), OMF_SELFTEST_SEED the random seed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"
#include "cpu.h"

#define MAX_ARGS 40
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
        if (strchr("bdgr@ow", g->kind)) {
            g->addr = (uint32_t)strtoul(spec, &end, 0);
            spec = *end == '=' ? end + 1 : end;
        }
        g->a = (uint32_t)strtoll(spec, &end, 0);
        g->b = g->a;
        if (end[0] == '.' && end[1] == '.') g->b = (uint32_t)strtoll(end + 2, &end, 0);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 's' || g->kind == 'g' || g->kind == '@') g->buf = heap_alloc(g->a + 16);
        if (g->kind == 'p' || g->kind == 'z' || g->kind == 'g') owner = g->buf;
        g->owner = owner;
        spec = *end == ',' ? end + 1 : end;
    }
    return n;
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

static void call_fn(guest_fn_t fn) {
    PUSH32(HOST_RETURN);
    shadow_stack[shadow_sp++] = HOST_RETURN;
    poll_counter = 0x7FFFFFFF;          /* no interrupts during the call */
    fn();
    shadow_sp--;
    poll_counter = 1;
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
            else if (args[i].kind == 'o') mem[args[i].owner + args[i].addr] = (uint8_t)x;
            else if (args[i].kind == 'w' || args[i].kind == '@') memcpy(mem + args[i].owner + args[i].addr, &x, 4);
            else if (args[i].kind == 'd' || args[i].kind == 'g') memcpy(mem + args[i].addr, &x, 4);
            else v[n++] = x;
        }
        for (int i = n - 1; i >= 4; i--) PUSH32(v[i]);
        if (n > 0) EAX = v[0];
        if (n > 1) EDX = v[1];
        if (n > 2) EBX = v[2];
        if (n > 3) ECX = v[3];
        ESI = rnd(), EDI = rnd(), EBP = rnd();
        save_regs(&before);
        uint32_t stack_lo = before.r[4] - 0x8000;     /* below ESP: dead after the call */
        memcpy(low0, mem, LOW_SIZE);
        memcpy(heap0, mem + HEAP_BASE, heap_size);

        call_fn(f->original);
        if (heap_top() - HEAP_BASE != heap_size) {       /* new DPMI memory can't be taken back for the second call */
            printf("  heap grew in run %d, stopping there\n", run);
            if (run < 3) failures = 1;                   /* too few runs to judge */
            break;
        }
        save_regs(&after_orig);
        memcpy(low1, mem, LOW_SIZE);
        memcpy(heap1, mem + HEAP_BASE, heap_size);

        memcpy(mem, low0, LOW_SIZE);
        memcpy(mem + HEAP_BASE, heap0, heap_size);
        load_regs(&before);
        call_fn(f->replacement);
        save_regs(&after_new);

        int bad = 0;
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
        for (uint32_t a = 0; a < LOW_SIZE; a++)
            if (mem[a] != low1[a] && !(a >= stack_lo && a < before.r[4])) {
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
    fflush(stdout);
    exit(failures ? 1 : 0);
}
