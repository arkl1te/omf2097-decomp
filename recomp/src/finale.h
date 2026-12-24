/* The moving pictures at the end of the one-player game, for scenes.c and what the window shows (finale.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the ending */
void finale_begin(int32_t part, uint32_t photo);
void finale_step(uint32_t step);
void finale_drawn(void);
void finale_frame_end(void);
void finale_leave(void);

/* for the window */
bool finale_draw(uint32_t *window, const uint8_t *screen);
