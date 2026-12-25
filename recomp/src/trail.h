/* The shadows that robots leave behind in some moves, as the window shows them (trail.c). Not part of the original. */
#pragma once
#include "guest.h"

/* for the robots (animate.c) */
void trail_leave(uint32_t side, gptr sprite, int32_t x, int32_t y, uint32_t flags);
void trail_shown_as(uint32_t side, gptr sprite, int32_t x, int32_t y, uint32_t flags);

/* for the picture that is put together from its parts (glide.c) */
void trail_clear(void);
bool trail_there(void);
void trail_frame_shown(void);
void trail_picture_begin(void);
void trail_draw(uint32_t *window, int32_t left, int32_t top, double frames);
void trail_over_shadow(uint32_t *window, int32_t left, int32_t top, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y);

/* The game's own shadows of this kind: an entry of the draw list shows one (sprite.c). */
void draw_list_left_behind(int32_t entry);
