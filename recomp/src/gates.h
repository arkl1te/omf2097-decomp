/* The gates that close at the end of the North American tournament, for tend.c and what the window shows (gates.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the ending */
void gates_begin(void);
void gates_drawn(void);
void gates_frame_end(void);
void gates_leave(void);

/* for draw_list_draw: the drawings in front of `GATES_FROM` come now */
enum { GATES_FROM = 45 };
extern bool gates_there;
void gates_behind(void);

/* for the window */
bool gates_draw(uint32_t *window, const uint8_t *screen);
