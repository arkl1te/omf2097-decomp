/* The robots shine in the light of the Stadium's lamps (shine.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void shine_begin(void);
void shine_stop(void);

/* for its picture (sprite.c, particles.c) */
bool shine_there(void);
void shine_frame_begin(void);
void shine_part_begin(uint32_t thing);
void shine_part_end(uint32_t thing);
void shine_frame_end(void);
void shine_frame_shown(void);

/* for what the window shows (particles.c, glide.c) */
void shine_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last);
void shine_scene_part(uint32_t *window, uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y, int32_t left, int32_t top);

/* How well the lamps light a robot (arena.c). */
int32_t robot_light(uint32_t har);
