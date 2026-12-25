/* The sky and the lightning at the end of the Katushai tournament, for tend.c and what the window shows (storm.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the ending */
void storm_begin(void);
void storm_frame_end(void);
void storm_leave(void);

/* for the window */
bool storm_draw(uint32_t *window, const uint8_t *screen);
