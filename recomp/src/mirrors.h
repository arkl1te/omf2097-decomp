/* The walls of the Ice Pit and the Stadium, which reflect (mirrors.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight */
void mirrors_begin(void);
void mirrors_stop(void);

/* for its picture (sprite.c, particles.c) */
bool mirrors_there(void);
void mirrors_frame_begin(void);
void mirrors_part_begin(void);
void mirrors_part_end(uint32_t thing);
void mirrors_frame_shown(void);
bool mirrors_is_lamp(uint32_t number);

/* for what the window shows (particles.c, glide.c) */
void mirrors_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
void mirrors_scene_begin(void);
void mirrors_scene_part(uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);
void mirrors_scene_draw(uint32_t *window, int32_t left, int32_t top);
void mirrors_over_shadow(uint32_t *window, int32_t left, int32_t top, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);
