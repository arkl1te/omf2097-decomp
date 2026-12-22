/* Game time, rewritten from the recompiled code. */
#include "guest.h"

/* Hundredths of a second. With the game's timer interrupt installed this counts its ticks
   (g_timer_rate times the BIOS rate); otherwise it reads the BIOS tick count. */
int32_t get_ticks(void) {
    int32_t t, rate;
    ICOUNT(32);
    if (U32(g_timer_installed)) {
        rate = (int16_t)((int32_t)(U16(g_timer_rate) * 0xB6) / 10);    /* interrupts per 10 s / 100 */
        t = (int32_t)U16(g_timer_ticks) * 100;
    } else {
        uint32_t ecx = ECX, edx = EDX;                                   /* the BIOS call changes them, the original keeps them */
        AH = 0;
        cpu_int(0x1A, 0);                                                /* BIOS: ticks since midnight */
        U16(g_bios_ticks_hi) = CX;
        U16(g_bios_ticks_lo) = DX;
        ECX = ecx;
        EDX = edx;
        t = (int32_t)(((uint32_t)U16(g_bios_ticks_hi) << 16) + U16(g_bios_ticks_lo)) * 100;
        rate = 18;
    }
    return t / rate;
}

/* A short busy wait (8000 iterations, interrupts still serviced). */
void delay_short(void) {
    for (int32_t i = 0; i < 8000; i++) {
        ICOUNT(3);
        IRQ_POLL_AT(0x365DCu);
    }
}

/* Wait n/10 hundredths of a second, keeping the sound, the network and (while pausing is allowed
   outside network games) the players' controls going. Stops early if the clock wraps around. */
void delay_ticks(int32_t n) {
    ICOUNT(12);
    uint32_t start = (uint32_t)get_ticks();
    do {
        ICOUNT(25);
        if ((uint32_t)get_ticks() >= start + (uint32_t)((int16_t)n / 10)) break;
        if (U8(g_pause_allowed) && !U8(g_net_mode)) {
            joystick_read(U32(g_controls));
            if (U32(g_player1)) call_guest(f_0514f0, U32(g_player1), 0, 0, 0);
            if (U32(g_player2)) call_guest(f_0514f0, U32(g_player2), 0, 0, 0);
        }
        sound_update();
        if (U8(g_net_mode)) call_guest(f_06a89f, 0, 0, 0, 0);
        IRQ_POLL_AT(0x55C80u);
    } while ((uint32_t)get_ticks() >= start);
}
