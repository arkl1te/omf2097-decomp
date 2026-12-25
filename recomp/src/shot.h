/* The shot of Jaguar's Concussion Cannon and Chronos's crystal, as the window shows it (shot.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight's picture (sprite.c, particles.c) */
void shots_clear(void);
void shots_frame_begin(void);
bool shot_is(uint32_t sprite);
void shot_part_begin(void);
void shot_part_end(uint32_t sprite, uint32_t thing, bool shadow);
void shots_frame_end(uint8_t *frame);
void shots_frame_shown(const uint8_t *frame);

/* for what the window shows (particles.c, glide.c, mirrors.c) */
bool shots_there(void);
uint8_t shots_glow_below(uint32_t pixel, uint8_t color);
void shots_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last);
bool shot_scene_draw(uint32_t *window, uint32_t thing, bool shadow, int32_t left, int32_t top);
void shots_reflect(uint8_t *colors);
