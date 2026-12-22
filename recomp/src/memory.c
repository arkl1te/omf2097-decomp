/* memory.cpp - allocation helpers, rewritten from the recompiled code. */
#include "guest.h"

#define MEMORY_CPP 0x81224u    /* "memory.cpp" */

/* Size of the largest free memory block (DPMI function 0500h). The full DPMI information
   structure is left in g_dpmi_free_info. */
uint32_t dpmi_largest_free_block(void) {
    ICOUNT(50);
    gptr frame = stack_alloc(0x28);                 /* int386x REGS (0x1C bytes) and SREGS */
    gptr regs = frame, sregs = frame + 0x1C;
    U32(regs) = 0x500;                              /* eax: get free memory information */
    memset(mem + sregs, 0, 0x0C);
    U16(sregs) = cpu.ds;                            /* es */
    U32(regs + 0x14) = g_dpmi_free_info;            /* edi: the buffer */
    call_guest(w_int386x, 0x31, regs, regs, sregs);
    stack_free(0x28);
    return U32(g_dpmi_free_info);
}

/* malloc that stops the game with "out of memory" instead of returning 0 (except for size 0). */
gptr mem_alloc(uint32_t size) {
    ICOUNT(15);
    gptr p = call_guest(w_malloc, size, 0, 0, 0);
    if (!p && size) fatal_message(0xA7, 0x59, MEMORY_CPP);
    return p;
}

/* free() that ignores null pointers. */
void mem_free(gptr p) {
    if (p) call_guest(w_free, p, 0, 0, 0);
}

/* Free the block *slot points to and clear it. */
void mem_free_slot(gptr slot) {
    ICOUNT(10);
    mem_free(U32(slot));
    U32(slot) = 0;
}
