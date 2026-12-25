/* The night sky of the Danger Room, where clouds drift (night.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void night_begin(void);
void night_stop(void);
void night_status_begin(void);
void night_status_end(void);

/* for its picture (particles.c) */
bool night_there(void);
void night_time_goes_by(double part);

/* for what the window shows (particles.c, glide.c) */
void night_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void night_scene_draw(uint32_t *window, int32_t left, int32_t top);
