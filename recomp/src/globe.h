/* What the spheres of the Fire Pit reflect (globe.c, for pearl.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "pearl.h"

enum { GLOBE_WIDTH = 25, GLOBE_HEIGHT = 20 };           /* their picture */

/* for the fight's picture (pearl.c, sprite.c) */
void globes_frame_begin(void);
void globe_part_begin(void);
void globe_part_end(uint32_t thing);
void globes_frame_shown(void);

/* for what the window shows (pearl.c, glide.c) */
void globes_scene_begin(void);
void globes_scene_part(uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);
void globes_scene_end(void);
struct globe_pixel { bool there; struct ice_color color; uint8_t glow; };
void globe_look(const struct ice_color *palette, float middle_x, float middle_y, struct globe_pixel to[GLOBE_HEIGHT][GLOBE_WIDTH]);
