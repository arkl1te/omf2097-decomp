/* Electricity and fire, which the game has painted into its pictures and the window draws itself (painted.c, electric.c, fire.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* for the fight's picture (sprite.c, glide.c, particles.c) */

void painted_clear(void);
void painted_frame_begin(void);
bool painted_is(uint32_t sprite, uint32_t thing, uint32_t mode);
void painted_part_begin(uint32_t sprite, int32_t x, int32_t y, uint32_t mode);
void painted_part_end(uint32_t sprite, uint32_t shown_sprite, uint32_t thing, int32_t x, int32_t y, uint32_t mode, uint32_t opacity);
void painted_hide_begin(uint32_t sprite, int32_t x, int32_t y, uint32_t mode);
void painted_hide_end(void);
bool painted_hides(uint32_t pixel, uint8_t *color);
void painted_frame_end(uint8_t *frame);
void painted_frame_shown(bool goes_on);

/* for the screen on which robots are chosen (pilots.c, sprite.c) */
void painted_choice_begin(void);
bool painted_choice(void);
void painted_choice_end(void);

/* for what the window shows (particles.c, glide.c) */
bool painted_there(void);
bool painted_glow_below(uint32_t pixel, uint8_t *glow);
void painted_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last);
void painted_scene_draw(uint32_t *window, uint32_t thing, int32_t left, int32_t top);
void painted_loose_draw(uint32_t *window, int32_t left, int32_t top, bool behind, const uint8_t *front, const uint8_t *menu, int32_t *first, int32_t *last);
bool painted_choice_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last);
const uint8_t *painted_fence(void);
