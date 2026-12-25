/* Which pixels on the screen give off light: lightning, shots, flames and explosions. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "particles.h"

enum { GLOW_ONE = 64 };                 /* the strength of a pixel that gives off light of just its own colour; 0 = none */
enum { GLOW_FROM = 24 };                /* the first row whose background shines: the names and bars at the top don't */
enum { GLOW_OFF, GLOW_LOW, GLOW_MEDIUM, GLOW_HIGH, GLOW_LEVELS };

/* the setting, in the VIDEO OPTIONS menu */
uint32_t glow_level(void);
void glow_level_set(uint32_t level);

/* for the window (runtime/host.c) */
extern uint8_t glow_layer[320 * PARTICLE_SCALE * 200 * PARTICLE_SCALE];    /* the same for what particles_draw draws */
bool glow_mark(uint8_t *rgba, uint32_t origin);

double glow_flash(void);
bool glow_flashes(void);

/* for scripts that colour the screen (anim.c) */
void glow_flash_note(uint32_t level, uint32_t colors);

/* for drawing sprites (sprite.c) */
void glow_frame_begin(bool fight);
void glow_sprite_begin(uint32_t sprite, uint32_t thing, bool shines);
void glow_before(uint32_t at, uint32_t count);
void glow_after(uint32_t at, uint32_t count);
void glow_sprite_end(void);
void glow_pose_begin(void);
void glow_pose_end(void);
void glow_cover_begin(void);
void glow_cover_end(void);
void glow_frame_end(void);
void glow_frame_shown(void);

/* for what is drawn between the game's frames (particles.c, glide.c, shot.c) */
uint8_t glow_drawn(uint32_t pixel);
const uint8_t *glow_of_background(void);
uint8_t glow_of_spark(uint8_t color);
uint8_t glow_of_shot(bool ray);
uint8_t glow_shown(uint32_t pixel);
