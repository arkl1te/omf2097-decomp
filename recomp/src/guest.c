#include "guest.h"

#include "runtime.h"

#define HOST_RETURN 0xFFFD0000u   /* return address standing for "back into host code" */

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
    if (cpu.ret != HOST_RETURN) fatal("guest function called from host code returned to 0x%x", cpu.ret);
    uint32_t result = EAX;
    EDX = saved_edx;
    EBX = saved_ebx;
    ECX = saved_ecx;
    ESI = saved_esi;
    EDI = saved_edi;
    EBP = saved_ebp;
    return result;
}
