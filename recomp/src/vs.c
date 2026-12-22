/* vs.cpp - the pre-fight "versus" screen, rewritten from the recompiled code (in progress). */
#include "guest.h"

/* Pick a random x within 80 pixels of `x` where the pixel 13 rows above y is dark (colour
   1..96), trying up to 1000 times. Gives x itself when none is found or y is below row 130. */
int32_t vs_random_dark_x(int32_t x, int32_t y) {
    ICOUNT(22);
    int32_t offset = 0x50, tries = 0;
    uint8_t c = 0;
    while ((c > 96 || c == 0) && (int16_t)tries < 1000) {
        offset = (int32_t)random_below(0xA0) - 0x50;
        tries++;
        ICOUNT(23);
        c = U8(U32(g_frame_buffer) + (uint32_t)((int16_t)y * 320) + (uint32_t)(int16_t)x + (uint32_t)(int16_t)offset - 0x1040);
    }
    if ((int16_t)tries < 1000 && (int16_t)y <= 0x82) return x + offset;
    return x;
}
