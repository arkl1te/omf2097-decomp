/* Guest CPU state, indirect dispatch, selectors, flags and x87 helpers. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "cpu.h"
#include "runtime.h"

struct cpu cpu;
uint8_t *mem;
uint64_t icount;

struct desc { uint32_t base, limit; uint8_t used; };
static struct desc ldt[1024];

/* ---- indirect dispatch ------------------------------------------------- */
static guest_fn_t lookup(uint32_t t) {
    unsigned lo = 0, hi = guest_fn_count;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (guest_fns[mid].addr < t) lo = mid + 1;
        else hi = mid;
    }
    return lo < guest_fn_count && guest_fns[lo].addr == t ? guest_fns[lo].fn : NULL;
}

void jump_indirect(uint32_t t) {
    guest_fn_t f = lookup(t);
    if (f) { f(); return; }
    if (host_vector_target(t)) return;
    fatal("indirect transfer to unknown code address 0x%x (ESP=0x%x)", t, ESP);
}

void call_indirect(uint32_t t) { jump_indirect(t); }

uint32_t shadow_stack[1 << 16];
unsigned shadow_sp;

/* A guest ret went somewhere other than the instruction after our call.
   Returns 1 once execution has come back to `expected`, 0 to unwind this C frame. */
int ret_mismatch(uint32_t expected) {
    static int trace = -1, n;
    if (trace < 0) trace = getenv("OMF_TRACE_RET") != NULL;
    while (cpu.ret != expected) {
        for (unsigned i = shadow_sp; i-- > 0;)
            if (shadow_stack[i] == cpu.ret) {
                if (trace && n++ < 200) logmsg("ret unwind: 0x%x -> caller frame 0x%x", expected, cpu.ret);
                return 0;
            }
        /* push addr / ret used as a jump */
        if (trace && n++ < 200) logmsg("ret used as jump to 0x%x (call site 0x%x)", cpu.ret, expected);
        uint32_t t = cpu.ret;
        shadow_stack[shadow_sp++] = expected;
        jump_indirect(t);
        shadow_sp--;
    }
    return 1;
}

/* Line coverage of src/ (linecover.py builds with gcov): count only inside verified calls. */
#ifdef OMF_LINES
#include <gcov.h>
void lines_reset(void) { __gcov_reset(); }
void lines_dump(void) { __gcov_dump(); }
#else
void lines_reset(void) {}
void lines_dump(void) {}
#endif

#ifdef OMF_TRACE
void snap_check_enter(uint32_t addr);
/* OMF_TRACE_FN="0x39524,0x654e4": log entry to these functions; OMF_TRACE_FN=all logs everything. */
/* OMF_COVERAGE=file: write "address calls" for every guest function entered, at exit. */
static uint32_t cov_count[0x80000];
static const char *cov_path;
static void cov_dump(void) {
    FILE *f = fopen(cov_path, "w");
    if (!f) return;
    for (uint32_t a = 0; a < 0x80000; a++)
        if (cov_count[a]) fprintf(f, "%06x %u\n", a + 0x10000, cov_count[a]);
    fclose(f);
}

void fn_enter(uint32_t addr) {
    static int cov_init;
    if (!cov_init) {
        cov_init = 1;
        cov_path = getenv("OMF_COVERAGE");
        if (cov_path) atexit(cov_dump);
    }
    if (cov_path && addr >= 0x10000 && addr < 0x90000) cov_count[addr - 0x10000]++;
    static uint32_t list[64];
    static int n = -1, all;
    if (n < 0) {
        n = 0;
        const char *e = getenv("OMF_TRACE_FN");
        if (e && !strcmp(e, "all")) all = 1;
        while (e && *e && n < 64) {
            char *end;
            list[n++] = (uint32_t)strtoul(e, &end, 16);
            e = *end ? end + 1 : end;
        }
    }
    int hit = all;
    for (int i = 0; i < n && !hit; i++) hit = list[i] == addr;
    if (hit)
        logmsg("call %06x from %06x  EAX=%08x EBX=%08x ECX=%08x EDX=%08x ESI=%08x EDI=%08x", addr, RD32(ESP), EAX,
               EBX, ECX, EDX, ESI, EDI);
    snap_check_enter(addr);
    selftest_enter(addr);
}

/* Software interrupts executed inside a snapshot window, replayed by difftest.py. */
static FILE *intlog;
int snap_active(void);
void snap_int_begin(void) {}
/* Record: tag, int, registers after, eflags, es/ds/fs/gs, number of written ranges, registers before. */
void snap_int_end(int n, uint32_t (*wr)[2], unsigned nwr, const uint32_t *pre_regs) {
    if (!intlog) return;
    uint32_t rec[16] = {0x544e49, (uint32_t)n, EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI, get_eflags(),
                        cpu.es, cpu.ds, cpu.fs, cpu.gs, nwr};
    fwrite(rec, 4, 16, intlog);
    fwrite(pre_regs, 4, 8, intlog);
    for (unsigned i = 0; i < nwr; i++) {
        /* Which register held the buffer address (EDX, EDI, EBX, ESI order), so the replay can
           find the reference's own buffer: hand-written code may place it elsewhere. */
        static const int order[4] = {2, 7, 3, 6};    /* indices into pre_regs: EAX ECX EDX EBX ESP EBP ESI EDI */
        uint32_t reg = 8;
        for (int k = 0; k < 4 && reg == 8; k++)
            if (pre_regs[order[k]] + SEGBASE_DS == wr[i][0] || pre_regs[order[k]] + SEGBASE_ES == wr[i][0])
                reg = (uint32_t)order[k];
        uint32_t rec2[3] = {wr[i][0], wr[i][1], reg};
        fwrite(rec2, 4, 3, intlog);
        fwrite(mem + wr[i][0], 1, wr[i][1], intlog);
    }
}

void snap_port_read(uint16_t port, int size, uint32_t value) {
    if (!intlog) return;
    uint32_t rec[4] = {0x4f4950, port, (uint32_t)size, value};
    fwrite(rec, 4, 4, intlog);
}

/* OMF_SNAP="addr[:nth]": dump machine state at entry to and return from the nth call of addr,
   for tools/recomp/difftest.py to replay in a reference emulator. With OMF_SNAP_EXIT=T the program
   ends right after that, or T seconds after the entry if the call hasn't returned by then. */
static uint32_t snap_addr, snap_nth = 1, snap_count, snap_esp, snap_ra;
static int snap_pending, snap_init;


static void snap_dump(const char *tag) {
    char path[512];
    const char *dir = getenv("OMF_SNAP_DIR") ? getenv("OMF_SNAP_DIR") : ".";
    snprintf(path, sizeof path, "%s/snap_%06x_%s.bin", dir, snap_addr, tag);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    uint32_t hdr[32] = {0x50414e53, snap_addr, snap_ra, EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI, get_eflags(),
                        cpu.es, cpu.cs, cpu.ss, cpu.ds, cpu.fs, cpu.gs};
    for (int i = 0; i < 6; i++) hdr[18 + i] = cpu.base[i];
    uint32_t regions[2][2] = {{0, 0x100000}, {HEAP_BASE, heap_top() - HEAP_BASE}};
    hdr[24] = 2;
    fwrite(hdr, 4, 32, f);
    for (int r = 0; r < 2; r++) {
        fwrite(regions[r], 4, 2, f);
        fwrite(mem + regions[r][0], 1, regions[r][1], f);
    }
    for (int i = 0; i < 1024; i++) {
        uint32_t e[3] = {ldt[i].base, ldt[i].limit, ldt[i].used};
        fwrite(e, 4, 3, f);
    }
    fclose(f);
    logmsg("snapshot %s written", path);
}

void snap_check_enter(uint32_t addr) {
    if (!snap_init) {
        snap_init = 1;
        const char *e = getenv("OMF_SNAP");
        if (e) {
            char *end;
            snap_addr = (uint32_t)strtoul(e, &end, 16);
            if (*end == ':') snap_nth = (uint32_t)strtoul(end + 1, NULL, 10);
        }
    }
    if (!snap_addr || addr != snap_addr || snap_pending) return;
    if (++snap_count != snap_nth) return;
    snap_esp = ESP;
    snap_ra = RD32(ESP);
    snap_dump("before");
    snap_pending = 1;
    lines_reset();
    char path[512];
    const char *dir = getenv("OMF_SNAP_DIR") ? getenv("OMF_SNAP_DIR") : ".";
    snprintf(path, sizeof path, "%s/snap_%06x_ints.bin", dir, snap_addr);
    intlog = fopen(path, "wb");
}

int snap_active(void) { return snap_pending; }

void fn_returned(void) {
    if (snap_pending && cpu.ret == snap_ra && ESP > snap_esp) {
        snap_pending = 0;
        lines_dump();
        snap_dump("after");
        if (intlog) { fclose(intlog); intlog = NULL; }
        if (getenv("OMF_SNAP_EXIT")) _exit(0);
    }
}

/* Called now and then while a snapshot waits for the function to return. */
void snap_check_time(void) {
    static uint64_t limit;
    const char *e = getenv("OMF_SNAP_EXIT");
    if (!e) return;
    if (!limit) limit = host_elapsed_ms() + strtoull(e, NULL, 10) * 1000;
    if (host_elapsed_ms() > limit) _exit(0);
}
#endif

void UNIMPL(uint32_t addr, const char *what) {
    fatal("unimplemented instruction at 0x%x: %s", addr, what);
}

void divide_error(uint32_t addr) {
    if (SELFTEST) selftest_divide_error();
    fatal("divide error at 0x%x (EAX=%08x EDX=%08x)", addr, EAX, EDX);
}

/* ---- selectors --------------------------------------------------------- */

uint16_t sel_alloc(uint32_t base, uint32_t limit) {
    for (unsigned i = 16; i < 1024; i++)
        if (!ldt[i].used) {
            ldt[i] = (struct desc){base, limit, 1};
            return (uint16_t)(i << 3 | 7);
        }
    fatal("out of selectors");
}

void sel_define(uint16_t sel, uint32_t base, uint32_t limit) {
    ldt[sel >> 3] = (struct desc){base, limit, 1};
}

int sel_set_base(uint16_t sel, uint32_t base) {
    if (!ldt[sel >> 3].used) return 0;
    ldt[sel >> 3].base = base;
    for (int s = 0; s < 6; s++) {
        uint16_t cur = (uint16_t[]){cpu.es, cpu.cs, cpu.ss, cpu.ds, cpu.fs, cpu.gs}[s];
        if ((cur >> 3) == (sel >> 3)) cpu.base[s] = base;
    }
    return 1;
}

int sel_set_limit(uint16_t sel, uint32_t limit) {
    if (!ldt[sel >> 3].used) return 0;
    ldt[sel >> 3].limit = limit;
    return 1;
}

void sel_free(uint16_t sel) { ldt[sel >> 3].used = 0; }

int sel_base(uint16_t sel, uint32_t *base) {
    if (!ldt[sel >> 3].used) return 0;
    *base = ldt[sel >> 3].base;
    return 1;
}

void seg_load(int seg, uint16_t sel) {
    uint32_t base = 0;
    if ((sel >> 3) != 0) {
        if (!ldt[sel >> 3].used) fatal("load of invalid selector 0x%x into segment %d", sel, seg);
        base = ldt[sel >> 3].base;
    }
    switch (seg) {
    case SEG_ES: cpu.es = sel; break;
    case SEG_CS: cpu.cs = sel; break;
    case SEG_SS: cpu.ss = sel; if (base) fatal("SS with non-zero base 0x%x", base); break;
    case SEG_DS: cpu.ds = sel; break;
    case SEG_FS: cpu.fs = sel; break;
    case SEG_GS: cpu.gs = sel; break;
    }
    cpu.base[seg] = base;
}

int op_verr(uint16_t sel) { return (sel >> 3) && ldt[sel >> 3].used; }

int op_lsl(uint32_t sel, uint32_t *limit) {
    sel &= 0xFFFF;
    if (!(sel >> 3) || !ldt[sel >> 3].used) return 0;
    *limit = ldt[sel >> 3].limit;
    return 1;
}

int op_lar(uint32_t sel, uint32_t *rights) {
    sel &= 0xFFFF;
    if (!(sel >> 3) || !ldt[sel >> 3].used) return 0;
    *rights = 0x00CFF300;
    return 1;
}

/* ---- flags --------------------------------------------------------------- */
uint32_t get_eflags(void) {
    return 0x0002 | (cpu.cf & 1) | (cpu.zf & 1) << 6 | (cpu.sf & 1) << 7 | (cpu.iflag & 1) << 9 |
           (cpu.df & 1) << 10 | (cpu.of & 1) << 11;
}

void set_eflags(uint32_t f) {
    cpu.cf = f & 1;
    cpu.zf = (f >> 6) & 1;
    cpu.sf = (f >> 7) & 1;
    cpu.iflag = (f >> 9) & 1;
    cpu.df = (f >> 10) & 1;
    cpu.of = (f >> 11) & 1;
}

/* ---- x87 ------------------------------------------------------------------- */
double RDF80(uint32_t a) {
    uint64_t m = RD64(a);
    uint16_t se = RD16(a + 8);
    int e = se & 0x7FFF;
    if (e == 0 && m == 0) return (se & 0x8000) ? -0.0 : 0.0;
    double v = ldexp((double)m, e - 16383 - 63);
    return (se & 0x8000) ? -v : v;
}

void WRF80(uint32_t a, double v) {
    uint16_t sign = signbit(v) ? 0x8000 : 0;
    v = fabs(v);
    if (v == 0) { WR64(a, 0); WR16(a + 8, sign); return; }
    int e;
    double f = frexp(v, &e);                 /* v = f * 2^e, 0.5 <= f < 1 */
    uint64_t m = (uint64_t)ldexp(f, 64);
    WR64(a, m);
    WR16(a + 8, sign | (uint16_t)(e - 1 + 16383));
}

double fpu_round(double v) {
    switch ((cpu.fpu_cw >> 10) & 3) {
    case 0: return nearbyint(v);
    case 1: return floor(v);
    case 2: return ceil(v);
    default: return trunc(v);
    }
}

void fpu_compare(double a, double b) {
    cpu.fpu_sw &= ~0x4500;
    if (isnan(a) || isnan(b)) cpu.fpu_sw |= 0x4500;
    else if (a < b) cpu.fpu_sw |= 0x0100;
    else if (a == b) cpu.fpu_sw |= 0x4000;
}

uint16_t fpu_status(void) { return (uint16_t)((cpu.fpu_sw & ~0x3800) | (cpu.top & 7) << 11); }

void fpu_init(void) {
    cpu.top = 0;
    cpu.fpu_sw = 0;
    cpu.fpu_cw = 0x037F;
}

void fpu_fprem(void) {
    /* fmod is exact like the x87's partial remainder; the quotient's low bits go to C1, C3, C0. */
    double a = ST(0), r = fmod(a, ST(1));
    long iq = (long)fabs(round((a - r) / ST(1)));
    ST(0) = r;
    cpu.fpu_sw &= ~0x4700;
    if (iq & 1) cpu.fpu_sw |= 0x0200;
    if (iq & 2) cpu.fpu_sw |= 0x4000;
    if (iq & 4) cpu.fpu_sw |= 0x0100;
}

/* fnsave/frstor use the 108-byte protected-mode layout. */
void fpu_save(uint32_t a) {
    WR32(a, cpu.fpu_cw);
    WR32(a + 4, fpu_status());
    WR32(a + 8, 0);
    for (int i = 12; i < 28; i += 4) WR32(a + i, 0);
    for (int i = 0; i < 8; i++) WRF80(a + 28 + 10 * i, ST(i));
}

void fpu_restore(uint32_t a) {
    cpu.fpu_cw = (uint16_t)RD32(a);
    uint16_t sw = (uint16_t)RD32(a + 4);
    cpu.top = (sw >> 11) & 7;
    cpu.fpu_sw = sw & ~0x3800;
    for (int i = 0; i < 8; i++) ST(i) = RDF80(a + 28 + 10 * i);
}
