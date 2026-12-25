/* The robot that poses at the end of the World Championship, for tend.c and what the window shows (champion.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the ending */
void champion_begin(int32_t model);
void champion_frame_end(void);
void champion_leave(void);

/* for draw_list_draw: before entry `i` is drawn */
extern bool champion_there;
void champion_entry(int32_t i);

/* for the window */
bool champion_draw(uint32_t *window, const uint8_t *screen);
