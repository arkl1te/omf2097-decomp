/* The shadows of the robots in the Stadium, one for each of its four racks of lamps (shadows.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight (stadium.c) */
void shadows_begin(void);
void shadows_stop(void);

/* for its picture (sprite.c, particles.c) */
bool shadows_there(void);
void shadows_frame_begin(void);
void shadows_part_begin(uint32_t thing);
void shadows_part_end(uint32_t thing, int32_t high);
void shadows_frame_end(uint8_t *frame);
void shadows_frame_shown(void);

/* for what the window shows (mirrors.c, glide.c) */
bool shadows_instead(uint32_t thing);
void shadows_moved(uint32_t thing, double down);
void shadows_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *robots, const uint8_t *frame, const uint8_t *background, const uint8_t *menu, int32_t *first, int32_t *last);
