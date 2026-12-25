/* The wind that Gargoyle makes in the air, as the window shows it (gusts.c). */
#pragma once
#include "guest.h"

/* for the robots (animate.c) */
void gusts_robot(gptr har, gptr sprite, int32_t x, int32_t y, uint32_t flags);

/* for what the window shows (particles.c) */
void gusts_clear(void);
void gusts_frame_shown(bool goes_on);
bool gusts_there(void);
void gusts_draw(uint32_t *window, int32_t left, int32_t top, bool behind, const uint8_t *over, int32_t *first, int32_t *last);
