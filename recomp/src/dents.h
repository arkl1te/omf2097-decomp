/* Dents and scratches on the robots in a fight, the more the more health they have lost (dents.c). Not part of the original. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

void dents_prepare(void);

/* for drawing the frame (sprite.c, particles.c, glide.c, mirrors.c, arena.c, newsroom.c) */
extern bool dents_noted;
void dents_frame_begin(bool fight);
void dents_sprite_begin(uint32_t sprite, uint32_t thing);
void dents_run(uint32_t at, uint32_t from, uint32_t count, bool mirrored, bool shaded);
void dents_sprite_end(void);
void dents_pose_begin(void);
void dents_pose_end(void);
void dents_frame_end(void);
uint8_t dents_color(uint32_t pixel, uint8_t color);
void dents_put(uint8_t *frame);
void dents_frame_shown(void);

/* for the mechanic's screen (shop.c) */
bool dents_mark(int32_t i, int32_t *x, int32_t *y, uint32_t *which, uint32_t *flags);

/* for the window (runtime/host.c) */
void dents_show(uint8_t *rgba, uint32_t origin);
