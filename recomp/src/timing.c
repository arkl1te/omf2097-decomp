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

/* The time a frame took, in ticks, at most `longest`; what is over is made up for in the next one. With 0 the time starts
   anew. If no tick has passed the runtime sleeps until the next one, where the original draws another frame. */
uint32_t ticks_since_last_frame(gptr unused, uint32_t longest_arg) {
    (void)unused;
    host_frame();
    int32_t longest = (int16_t)longest_arg, now = get_ticks(), step = 0;
    ICOUNT(20);
    U32(g_frame_now) = (uint32_t)now;
    if (longest) {
        int32_t last = I32(g_frame_time);
        if (last > now) last = now;
        step = now - last;
        if (step > longest) step = longest;
        U32(g_frame_step) = (uint32_t)step;
        now = last + step;
    }
    U32(g_frame_time) = (uint32_t)now;
    if (!(uint16_t)step) idle_until_next_tick();
    return (uint32_t)step;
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
            if (U32(g_player1)) har_poll_input(U32(g_player1), 0);
            if (U32(g_player2)) har_poll_input(U32(g_player2), 0);
        }
        sound_update();
        if (U8(g_net_mode)) call_guest(net_lib_poll, 0, 0, 0, 0);
        IRQ_POLL_AT(0x55C80u);
    } while ((uint32_t)get_ticks() >= start);
}
