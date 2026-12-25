/* The flag and the clouds at the end of the WAR Invitational, for tend.c and what the window shows (banner.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the ending */
void banner_begin(int32_t model);
void banner_frame_end(void);
void banner_leave(void);

/* for the window */
bool banner_draw(uint32_t *window, const uint8_t *screen);
