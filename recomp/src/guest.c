#include "guest.h"

#include <stdarg.h>

#include "runtime.h"

#define HOST_RETURN 0xFFFD0000u   /* return address standing for "back into host code" */

uint32_t call_guest_edx;

uint32_t call_guest(void (*fn)(void), uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx) {
    uint32_t saved_edx = EDX, saved_ebx = EBX, saved_ecx = ECX, saved_esi = ESI, saved_edi = EDI, saved_ebp = EBP;
    EAX = eax;
    EDX = edx;
    EBX = ebx;
    ECX = ecx;
    PUSH32(HOST_RETURN);
    shadow_stack[shadow_sp++] = HOST_RETURN;
    fn();
    shadow_sp--;
    FN_RETURNED();
    if (cpu.ret != HOST_RETURN) fatal("guest function called from host code returned to 0x%x", cpu.ret);
    uint32_t result = EAX;
    call_guest_edx = EDX;
    EDX = saved_edx;
    EBX = saved_ebx;
    ECX = saved_ecx;
    ESI = saved_esi;
    EDI = saved_edi;
    EBP = saved_ebp;
    return result;
}

static uint32_t callback_address;
static void run_callback(void) { call_indirect(callback_address); }

uint32_t call_guest_at(uint32_t address, uint32_t eax, uint32_t edx, uint32_t ebx, uint32_t ecx) {
    callback_address = address;
    return call_guest(run_callback, eax, edx, ebx, ecx);
}

enum { CDECL_ARGS = 24 };
uint32_t call_guest_cdecl(void (*fn)(void), int nargs, ...) {
    uint32_t args[CDECL_ARGS];
    if (nargs > CDECL_ARGS) fatal("call_guest_cdecl: %i arguments", nargs);
    va_list ap;
    va_start(ap, nargs);
    for (int i = 0; i < nargs; i++) args[i] = va_arg(ap, uint32_t);
    va_end(ap);
    for (int i = nargs - 1; i >= 0; i--) PUSH32(args[i]);
    uint32_t r = call_guest(fn, EAX, EDX, EBX, ECX);
    ESP += 4 * (uint32_t)nargs;
    return r;
}

void chain_interrupt(gptr far_vector) {
    uint32_t target = U32(far_vector);
    uint16_t selector = U16(far_vector + 4);
    PUSH32(get_eflags());
    PUSH32(cpu.cs);
    seg_load(SEG_CS, selector);
    PUSH32(HOST_RETURN);
    shadow_stack[shadow_sp++] = HOST_RETURN;
    call_indirect(target);
    shadow_sp--;
    FN_RETURNED();
    if (cpu.ret != HOST_RETURN) fatal("chained interrupt handler returned to 0x%x", cpu.ret);
}
