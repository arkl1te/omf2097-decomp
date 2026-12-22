/* Helpers for hand-written replacements of guest functions (see `replace` in
   tools/recomp/symbols.txt). The game's data stays in guest memory, so these functions read
   and write it through typed views at guest addresses; DS is flat once the game is running. */
#pragma once
#include <string.h>

#include "cpu.h"
#include "funcs.h"
#include "symbols.h"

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
static inline void gstrcpy(gptr dst, gptr src) { gmemcpy(dst, src, (uint32_t)strlen(gstr(src)) + 1); }

/* Call a (still generated) guest function with Watcom register arguments; returns EAX.
   EDX, EBX, ECX, ESI, EDI and EBP are restored afterwards, as the guest ABI expects. */
uint32_t call_guest(void (*fn)(void), uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx);
extern uint32_t call_guest_edx;    /* EDX as the last call_guest() callee left it (second result) */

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
