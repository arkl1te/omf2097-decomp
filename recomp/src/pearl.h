/* The spheres of the Ice Pit, as the window shows them (pearl.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight's picture (sprite.c, particles.c) */
void pearls_frame_begin(void);
void pearl_part_begin(uint32_t sprite);
void pearl_part_end(uint32_t thing, uint32_t opacity);
void pearls_frame_shown(void);

/* for what the window shows (particles.c, glide.c) */
void pearls_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last);
bool pearl_scene_draw(uint32_t *window, uint32_t thing, int32_t x, int32_t y);
