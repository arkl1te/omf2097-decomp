/* Runtime for the statically recompiled MASTER.DAT: guest CPU state and helpers. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef union {
    uint32_t d;
    uint16_t w;
    struct { uint8_t l, h; } b;
} reg32_t;

enum { SEG_ES, SEG_CS, SEG_SS, SEG_DS, SEG_FS, SEG_GS };

struct cpu {
    reg32_t a, c, d, b, sp, bp, si, di;
    uint32_t cf, zf, sf, of, df, iflag;
    uint16_t es, cs, ss, ds, fs, gs;
    uint32_t base[6];               /* cached segment bases, indexed by SEG_* */
    uint32_t ret;                   /* address the last ret/iretd actually returned to */
    double st[8];                   /* x87 register stack, st[top] is ST(0) */
    unsigned top;
    uint16_t fpu_sw, fpu_cw;
};

extern struct cpu cpu;
extern uint8_t *mem;                /* 4 GiB guest linear address space */

#define EAX cpu.a.d
#define ECX cpu.c.d
#define EDX cpu.d.d
#define EBX cpu.b.d
#define ESP cpu.sp.d
#define EBP cpu.bp.d
#define ESI cpu.si.d
#define EDI cpu.di.d
#define AX cpu.a.w
#define CX cpu.c.w
#define DX cpu.d.w
#define BX cpu.b.w
#define SP cpu.sp.w
#define BP cpu.bp.w
#define SI cpu.si.w
#define DI cpu.di.w
#define AL cpu.a.b.l
#define CL cpu.c.b.l
#define DL cpu.d.b.l
#define BL cpu.b.b.l
#define AH cpu.a.b.h
#define CH cpu.c.b.h
#define DH cpu.d.b.h
#define BH cpu.b.b.h

#define SEGBASE_ES cpu.base[SEG_ES]
#define SEGBASE_CS cpu.base[SEG_CS]
#define SEGBASE_SS cpu.base[SEG_SS]
#define SEGBASE_DS cpu.base[SEG_DS]
#define SEGBASE_FS cpu.base[SEG_FS]
#define SEGBASE_GS cpu.base[SEG_GS]

/* ---- memory ---------------------------------------------------------- */
typedef uint16_t __attribute__((may_alias, aligned(1))) u16a;
typedef uint32_t __attribute__((may_alias, aligned(1))) u32a;
typedef uint64_t __attribute__((may_alias, aligned(1))) u64a;
typedef float __attribute__((may_alias, aligned(1))) f32a;
typedef double __attribute__((may_alias, aligned(1))) f64a;

#define RD8(a) (mem[(uint32_t)(a)])
#define RD16(a) (*(u16a *)(mem + (uint32_t)(a)))
#define RD32(a) (*(u32a *)(mem + (uint32_t)(a)))
#define RD64(a) (*(u64a *)(mem + (uint32_t)(a)))
#define WR8(a, v) (mem[(uint32_t)(a)] = (uint8_t)(v))
#define WR16(a, v) (*(u16a *)(mem + (uint32_t)(a)) = (uint16_t)(v))
#define WR32(a, v) (*(u32a *)(mem + (uint32_t)(a)) = (uint32_t)(v))
#define WR64(a, v) (*(u64a *)(mem + (uint32_t)(a)) = (uint64_t)(v))
#define RDF32(a) ((double)*(f32a *)(mem + (uint32_t)(a)))
#define RDF64(a) (*(f64a *)(mem + (uint32_t)(a)))
#define WRF32(a, v) (*(f32a *)(mem + (uint32_t)(a)) = (float)(v))
#define WRF64(a, v) (*(f64a *)(mem + (uint32_t)(a)) = (double)(v))

/* Guest memory as lvalues, by segment: M = data (DS), S = stack and other flat accesses with
   no segment base, ES/FS/GS = explicit overrides. Used by the generated code. */
#define SEGMEM(T, base, a) (*(T *)(mem + (uint32_t)((base) + (uint32_t)(a))))
#define M8(a) SEGMEM(uint8_t, SEGBASE_DS, a)
#define M16(a) SEGMEM(u16a, SEGBASE_DS, a)
#define M32(a) SEGMEM(u32a, SEGBASE_DS, a)
#define M64(a) SEGMEM(u64a, SEGBASE_DS, a)
#define S8(a) SEGMEM(uint8_t, 0, a)
#define S16(a) SEGMEM(u16a, 0, a)
#define S32(a) SEGMEM(u32a, 0, a)
#define S64(a) SEGMEM(u64a, 0, a)
#define ES8(a) SEGMEM(uint8_t, SEGBASE_ES, a)
#define ES16(a) SEGMEM(u16a, SEGBASE_ES, a)
#define ES32(a) SEGMEM(u32a, SEGBASE_ES, a)
#define FS8(a) SEGMEM(uint8_t, SEGBASE_FS, a)
#define FS16(a) SEGMEM(u16a, SEGBASE_FS, a)
#define FS32(a) SEGMEM(u32a, SEGBASE_FS, a)
#define GS8(a) SEGMEM(uint8_t, SEGBASE_GS, a)
#define GS16(a) SEGMEM(u16a, SEGBASE_GS, a)
#define GS32(a) SEGMEM(u32a, SEGBASE_GS, a)
double RDF80(uint32_t a);
void WRF80(uint32_t a, double v);

/* ---- stack ------------------------------------------------------------ */
#define PUSH32(v) do { uint32_t _v = (uint32_t)(v); ESP -= 4; WR32(ESP, _v); } while (0)
#define PUSH16(v) do { uint16_t _v = (uint16_t)(v); ESP -= 2; WR16(ESP, _v); } while (0)
static inline uint32_t POP32(void) { uint32_t v = RD32(ESP); ESP += 4; return v; }
static inline uint16_t POP16(void) { uint16_t v = RD16(ESP); ESP += 2; return v; }

/* ---- control flow -------------------------------------------------------- */
typedef void (*guest_fn_t)(void);
struct guest_fn { uint32_t addr; guest_fn_t fn; };
struct replaced_fn { uint32_t addr; guest_fn_t original, replacement; int ret_bits; const char *name; int stack_only; };   /* stack_only: no arguments in registers */
extern const struct replaced_fn replaced_fns[];
extern const unsigned replaced_fn_count;
extern const struct replaced_fn replaced_isrs[];       /* interrupt handlers; ends with address 0 */
extern const struct guest_fn guest_fns[];
extern const unsigned guest_fn_count;
extern const uint32_t guest_entry, guest_initial_esp;

void call_indirect(uint32_t target);   /* target's ret leaves the pushed return address in cpu.ret */
void jump_indirect(uint32_t target);
_Noreturn void UNIMPL(uint32_t addr, const char *what);

/* A guest ret that does not return to our call site (get-PC thunks, longjmp)
   unwinds C frames until one whose return address matches. */
extern uint32_t shadow_stack[];
extern unsigned shadow_sp;
int ret_mismatch(uint32_t expected);
#ifdef OMF_TRACE
void fn_returned(void);
int snap_active(void);
void snap_check_time(void);               /* OMF_SNAP_EXIT */
void snap_int_end(int n, uint32_t (*wr)[2], unsigned nwr, const uint32_t *pre_regs);
void snap_port_read(uint16_t port, int size, uint32_t value);
#define FN_RETURNED() fn_returned()
#else
#define FN_RETURNED() ((void)0)
#endif
/* Guest `ret` / `ret n`: the popped address tells the caller where execution continues. */
#define RET() do { cpu.ret = POP32(); FN_RETURNED(); return; } while (0)
#define RET_N(n) do { cpu.ret = POP32(); ESP += (n); FN_RETURNED(); return; } while (0)
#define CALL(fn, ra) do { PUSH32(ra); shadow_stack[shadow_sp++] = (ra); fn(); shadow_sp--; FN_RETURNED(); \
                          if (cpu.ret != (uint32_t)(ra) && !ret_mismatch(ra)) return; } while (0)
#define CALL_INDIRECT(t, ra) do { uint32_t _t = (t); PUSH32(ra); shadow_stack[shadow_sp++] = (ra); \
                                  call_indirect(_t); shadow_sp--; FN_RETURNED(); \
                                  if (cpu.ret != (uint32_t)(ra) && !ret_mismatch(ra)) return; } while (0)

#ifdef OMF_TRACE
void fn_enter(uint32_t addr);
#define FN_ENTER(a) fn_enter(a)
/* While the self-test runs an original, the functions it calls must be originals too. */
extern int run_originals;
/* Leave the original's mistakes in the hand-written code, see FIXED in src/guest.h. */
extern int keep_mistakes;
#define ORIGINAL_IF_CHOSEN(guest_fn) do { if (run_originals) { guest_fn(); return; } } while (0)
#else
#define ORIGINAL_IF_CHOSEN(guest_fn) ((void)0)
#define FN_ENTER(a) ((void)0)
#endif

/* ---- interrupts / devices --------------------------------------------- */
/* Guest instructions executed (each rep-string iteration counts as one, like DOSBox's
   cycles); drives the CPU speed limit in irq_check. Generated code adds per basic block; a
   hand-written function in src/ must add what its original cost (the ICOUNTs in guest_<name>,
   per loop where the work varies), or the game speeds up as hot code gets rewritten. */
extern uint64_t icount;
#define ICOUNT(n) (icount += (n))
/* What is counted between these two takes no guest time, so it can't slow a fight down (they nest).
   For the work on particles, see is_particle() in src/objects.c. */
extern int cost_free_depth;
void cost_free_begin(void);
void cost_free_end(void);
/* The same for loading (they nest), which in the original took as long as an old PC needed for it. Waits for the
   screen's retrace, as in fades, still take their time. False if loading should be as slow as in the original. */
bool loading_is_fast(void);
void loading_begin(void);
void loading_end(void);
extern int poll_counter;
void irq_check(void);
extern uint32_t poll_addr;
#define IRQ_POLL() do { if (__builtin_expect(--poll_counter <= 0, 0)) irq_check(); } while (0)
/* Loop back-edge: remember where, so irq_check can recognise a guest spinning on one loop. */
#define IRQ_POLL_AT(a) do { poll_addr = (a); IRQ_POLL(); } while (0)

void cpu_int(int n, uint32_t next);
void seg_load(int seg, uint16_t sel);
uint32_t get_eflags(void);
void set_eflags(uint32_t f);

uint8_t io_in8(uint16_t port);
uint16_t io_in16(uint16_t port);
uint32_t io_in32(uint16_t port);
void io_out8(uint16_t port, uint8_t v);
void io_out16(uint16_t port, uint16_t v);
void io_out32(uint16_t port, uint32_t v);

int op_verr(uint16_t sel);
int op_lsl(uint32_t sel, uint32_t *limit);
int op_lar(uint32_t sel, uint32_t *rights);

/* ---- division ----------------------------------------------------------- */
_Noreturn void divide_error(uint32_t addr);
static inline void op_div8(uint8_t s, uint32_t at) {
    if (!s) divide_error(at);
    uint16_t n = AX, q = n / s;
    if (q > 0xFF) divide_error(at);
    AL = (uint8_t)q; AH = (uint8_t)(n % s);
}
static inline void op_div16(uint16_t s, uint32_t at) {
    if (!s) divide_error(at);
    uint32_t n = ((uint32_t)DX << 16) | AX, q = n / s;
    if (q > 0xFFFF) divide_error(at);
    AX = (uint16_t)q; DX = (uint16_t)(n % s);
}
static inline void op_div32(uint32_t s, uint32_t at) {
    if (!s) divide_error(at);
    uint64_t n = ((uint64_t)EDX << 32) | EAX, q = n / s;
    if (q > 0xFFFFFFFFull) divide_error(at);
    EAX = (uint32_t)q; EDX = (uint32_t)(n % s);
}
static inline void op_idiv8(uint8_t s, uint32_t at) {
    if (!s) divide_error(at);
    int16_t n = (int16_t)AX; int32_t q = n / (int8_t)s;
    if (q > 127 || q < -128) divide_error(at);
    AL = (uint8_t)q; AH = (uint8_t)(n % (int8_t)s);
}
static inline void op_idiv16(uint16_t s, uint32_t at) {
    if (!s) divide_error(at);
    int32_t n = (int32_t)(((uint32_t)DX << 16) | AX); int32_t q = n / (int16_t)s;
    if (q > 32767 || q < -32768) divide_error(at);
    AX = (uint16_t)q; DX = (uint16_t)(n % (int16_t)s);
}
static inline void op_idiv32(uint32_t s, uint32_t at) {
    if (!s) divide_error(at);
    int64_t n = (int64_t)(((uint64_t)EDX << 32) | EAX);
    if ((int32_t)s == -1 && n == INT64_MIN) divide_error(at);
    int64_t q = n / (int32_t)s;
    if (q > INT32_MAX || q < INT32_MIN) divide_error(at);
    EAX = (uint32_t)q; EDX = (uint32_t)(n % (int32_t)s);
}

/* ---- rotates (always update CF/OF when the count is non-zero) ------------- */
#define ROT(bits, T)                                                                 \
    static inline T op_rol##bits(T v, unsigned k) {                                  \
        if (!(k & 31)) return v;                                                     \
        k %= bits; T r = k ? (T)((v << k) | (v >> (bits - k))) : v;                  \
        cpu.cf = r & 1; cpu.of = ((r >> (bits - 1)) ^ r) & 1; return r;               \
    }                                                                                \
    static inline T op_ror##bits(T v, unsigned k) {                                  \
        if (!(k & 31)) return v;                                                     \
        k %= bits; T r = k ? (T)((v >> k) | (v << (bits - k))) : v;                  \
        cpu.cf = (r >> (bits - 1)) & 1; cpu.of = ((r >> (bits - 1)) ^ (r >> (bits - 2))) & 1; \
        return r;                                                                    \
    }                                                                                \
    static inline T op_rcl##bits(T v, unsigned k) {                                  \
        k = (k & 31) % (bits + 1);                                                   \
        while (k--) { uint32_t c = (v >> (bits - 1)) & 1; v = (T)((v << 1) | cpu.cf); cpu.cf = c; } \
        cpu.of = ((v >> (bits - 1)) & 1) ^ cpu.cf; return v;                         \
    }                                                                                \
    static inline T op_rcr##bits(T v, unsigned k) {                                  \
        k = (k & 31) % (bits + 1);                                                   \
        if (k) cpu.of = ((v >> (bits - 1)) & 1) ^ cpu.cf;                            \
        while (k--) { uint32_t c = v & 1; v = (T)((v >> 1) | ((T)cpu.cf << (bits - 1))); cpu.cf = c; } \
        return v;                                                                    \
    }
ROT(8, uint8_t)
ROT(16, uint16_t)
ROT(32, uint32_t)
#undef ROT

/* ---- string instructions --------------------------------------------------- */
#define STEP(n) (cpu.df ? -(int32_t)(n) : (int32_t)(n))
#define STR_OPS(bits, n, T)                                                             \
    static inline void op_movs##bits(uint32_t sb) {                                    \
        WR##bits(SEGBASE_ES + EDI, RD##bits(sb + ESI)); ESI += STEP(n); EDI += STEP(n); \
    }                                                                                  \
    static inline void op_rep_movs##bits(uint32_t sb) {                                \
        if (!cpu.df && SEGBASE_ES == 0 && sb == 0) {                                   \
            uint32_t c = ECX; icount += c; for (uint32_t i = 0; i < c; i++)                         \
                WR##bits(EDI + i * n, RD##bits(ESI + i * n));                          \
            ESI += c * n; EDI += c * n; ECX = 0; return;                               \
        }                                                                              \
        while (ECX) { op_movs##bits(sb); ECX--; icount++; }                                      \
    }                                                                                  \
    static inline void op_stos##bits(uint32_t sb) {                                    \
        (void)sb; WR##bits(SEGBASE_ES + EDI, (T)EAX); EDI += STEP(n);                   \
    }                                                                                  \
    static inline void op_rep_stos##bits(uint32_t sb) {                                \
        while (ECX) { op_stos##bits(sb); ECX--; icount++; }                                      \
    }                                                                                  \
    static inline void op_lods##bits(uint32_t sb) {                                    \
        T v = RD##bits(sb + ESI); if (n == 4) EAX = v; else if (n == 2) AX = (uint16_t)v; else AL = (uint8_t)v; \
        ESI += STEP(n);                                                                \
    }                                                                                  \
    static inline void op_rep_lods##bits(uint32_t sb) {                                \
        while (ECX) { op_lods##bits(sb); ECX--; icount++; }                                      \
    }                                                                                  \
    static inline void cmp_flags##bits(T a, T b) {                                     \
        T r = (T)(a - b); cpu.cf = a < b; cpu.zf = r == 0; cpu.sf = (r >> (bits - 1)) & 1; \
        cpu.of = (((a ^ b) & (a ^ r)) >> (bits - 1)) & 1;                              \
    }                                                                                  \
    static inline void op_scas##bits(uint32_t sb) {                                    \
        (void)sb; cmp_flags##bits((T)EAX, RD##bits(SEGBASE_ES + EDI)); EDI += STEP(n); \
    }                                                                                  \
    static inline void op_repe_scas##bits(uint32_t sb) {                               \
        while (ECX) { op_scas##bits(sb); ECX--; icount++; if (!cpu.zf) break; }                  \
    }                                                                                  \
    static inline void op_repne_scas##bits(uint32_t sb) {                              \
        while (ECX) { op_scas##bits(sb); ECX--; icount++; if (cpu.zf) break; }                   \
    }                                                                                  \
    static inline void op_cmps##bits(uint32_t sb) {                                    \
        cmp_flags##bits(RD##bits(sb + ESI), RD##bits(SEGBASE_ES + EDI));               \
        ESI += STEP(n); EDI += STEP(n);                                                \
    }                                                                                  \
    static inline void op_repe_cmps##bits(uint32_t sb) {                               \
        while (ECX) { op_cmps##bits(sb); ECX--; icount++; if (!cpu.zf) break; }                  \
    }                                                                                  \
    static inline void op_repne_cmps##bits(uint32_t sb) {                              \
        while (ECX) { op_cmps##bits(sb); ECX--; icount++; if (cpu.zf) break; }                   \
    }
STR_OPS(8, 1, uint8_t)
STR_OPS(16, 2, uint16_t)
STR_OPS(32, 4, uint32_t)
#undef STR_OPS
#define op_repne_movs8 op_rep_movs8
#define op_repne_movs16 op_rep_movs16
#define op_repne_movs32 op_rep_movs32
#define op_repe_movs8 op_rep_movs8
#define op_repe_movs16 op_rep_movs16
#define op_repe_movs32 op_rep_movs32

/* ---- x87 --------------------------------------------------------------------- */
#define ST(i) cpu.st[(cpu.top + (i)) & 7]
static inline void fpu_push(double v) { cpu.top = (cpu.top - 1) & 7; cpu.st[cpu.top] = v; }
static inline void fpu_pop(void) { cpu.top = (cpu.top + 1) & 7; }
static inline void fpu_clear_c2(void) { cpu.fpu_sw &= ~0x0400; }
double fpu_round(double v);
void fpu_compare(double a, double b);
uint16_t fpu_status(void);
void fpu_init(void);
void fpu_fprem(void);
void fpu_save(uint32_t a);
void fpu_restore(uint32_t a);
