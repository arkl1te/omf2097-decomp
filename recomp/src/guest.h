/* Helpers for hand-written replacements of guest functions (see `replace` in
   tools/recomp/symbols.txt). The game's data stays in guest memory, so these functions read
   and write it through typed views at guest addresses; DS is flat once the game is running. */
#pragma once
#include <string.h>

#include "cpu.h"
#include "funcs.h"
#include "structs.h"
#include "symbols.h"

/* Hand-written code has fewer loop turns that check for interrupts (IRQ_POLL) than the original,
   so counting its cost checks as well, about every 16000 instructions (1 ms). Without this the
   timer ticks and key presses that arrive during a long function are seen late. */
#undef ICOUNT
static inline void count_cost(int32_t n) {
    if (n < 0) return;      /* the size of something clipped away */
    icount += (uint32_t)n;
    if (__builtin_expect((poll_counter -= n / 8 + 1) <= 0, 0)) irq_check();
}
#define ICOUNT(n) count_cost((int32_t)(n))

/* A place where the self-test can start (OMF_SELFTEST_IN=ADDR), for functions that hand-written code
   calls directly, without passing their original address. */
#ifdef OMF_TRACE
void selftest_enter(uint32_t addr);
#define TEST_POINT(addr) selftest_enter(addr)
#else
#define TEST_POINT(addr) ((void)0)
#endif

/* False when the original's mistakes should stay as they are, so that the self-tests can compare with it: see
   "Bugs fixed" in the README. The normal build always has the fixes. */
#ifdef OMF_TRACE
#define FIXED (!keep_mistakes)
#else
#define FIXED true
#endif

/* What the runtime does for the game's own functions (runtime/hooks.c). */
void host_frame(void);
void host_fatal_error(uint32_t text, uint32_t line, uint32_t file);
void idle_until_next_tick(void);

typedef int16_t __attribute__((may_alias, aligned(1))) i16a;
typedef int32_t __attribute__((may_alias, aligned(1))) i32a;

#define U8(a) (*(uint8_t *)(mem + (uint32_t)(a)))
#define U16(a) (*(u16a *)(mem + (uint32_t)(a)))
#define U32(a) (*(u32a *)(mem + (uint32_t)(a)))
#define I8(a) (*(int8_t *)(mem + (uint32_t)(a)))
#define I16(a) (*(i16a *)(mem + (uint32_t)(a)))
#define I32(a) (*(i32a *)(mem + (uint32_t)(a)))

static inline char *gstr(gptr a) { return (char *)(mem + a); }
static inline void gmemcpy(gptr dst, gptr src, uint32_t n) { memmove(mem + dst, mem + src, n); }
/* `dst` wraps around at 4 GB like every guest address; a sum with `mem` would not. */
static inline void gmemset(gptr dst, uint32_t value, uint32_t n) { memset(mem + dst, (uint8_t)value, n); }
static inline void gstrcpy(gptr dst, gptr src) { gmemcpy(dst, src, (uint32_t)strlen(gstr(src)) + 1); }
static inline void gstrcat(gptr dst, gptr src) { gstrcpy(dst + (uint32_t)strlen(gstr(dst)), src); }

/* Call a (still generated) guest function with Watcom register arguments; returns EAX.
   EDX, EBX, ECX, ESI, EDI and EBP are restored afterwards, as the guest ABI expects. */
uint32_t call_guest(void (*fn)(void), uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx);
extern uint32_t call_guest_edx;    /* EDX as the last call_guest() callee left it (second result) */

/* The same for a function known by its guest address (callbacks). */
uint32_t call_guest_at(uint32_t address, uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx);

/* Call a guest function that takes its arguments on the stack (Watcom cdecl: variadic functions
   such as sprintf, and open). Arguments are given in C order; the caller pops them. */
uint32_t call_guest_cdecl(void (*fn)(void), int nargs, ...);

/* Scratch space on the guest stack, for buffers guest functions write into. Release in reverse
   order with the same size. */
static inline gptr stack_alloc(uint32_t size) { ESP -= (size + 3) & ~3u; return ESP; }
static inline void stack_free(uint32_t size) { ESP += (size + 3) & ~3u; }

/* Call the interrupt handler whose far pointer (offset, selector) is at `far_vector`, as
   `pushfd; call far [far_vector]` does: used by handlers that chain to the previous one. */
void chain_interrupt(gptr far_vector);

#include "shared.h"
