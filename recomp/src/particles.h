/* What the window shows between the game's frames: sparks and scrap (particles.c), and in slow motion everything (glide.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PARTICLE_SCALE 4                /* both are drawn with so many times the game's resolution */

/* for the window (runtime/host.c) */
bool particles_draw(uint32_t *pixels, uint32_t origin, int32_t *top, int32_t *bottom);

/* for the fight */
bool particles_smooth(void);
void particles_prepare(void);
void particles_clear(void);
void particles_fight_ends(void);
void particles_for_photo(bool on);
void particles_get_covered(double part);
bool particle_replaces(uint32_t o);
void particle_start(uint32_t index, uint32_t o);
/* Where something is scattered, and how fast it is: the middle, and by how much it differs at most to both sides. */
struct scatter { double x, y, around_x, around_y, speed_x, speed_y, differs_x, differs_y; };
void particles_add(uint32_t o, uint32_t more, const struct scatter *from);
void particle_note(uint32_t index, uint32_t o, uint32_t mode, uint32_t opacity, bool casts_shadow);

/* for its picture */
void particles_frame_begin(void);
void particles_drawing_begin(void);
void particles_front_begin(void);
void particles_front_end(bool robot);
void particles_frame_end(void);
void particles_frame_shown(void);
void particles_into(uint32_t *window, int32_t left, int32_t top, bool behind);
void particles_rain_into(uint32_t *window, int32_t left, int32_t top, const uint8_t *bare);

/* ---- glide.c ---- */

/* Things that can move: an object by its place in the arena's list, a robot by its side, a screen animation by its number. */
enum { GLIDE_OBJECT = 1, GLIDE_ROBOT = GLIDE_OBJECT + 200, GLIDE_ANIMATION = GLIDE_ROBOT + 2, GLIDE_THINGS = GLIDE_ANIMATION + 50 };

double glide_progress(void);
void glide_step(uint32_t step, uint32_t steps);
void glide_status(bool on);
uint64_t glide_frame_ends(void);
bool glide_picture(uint32_t *picture, const uint8_t *bare);
void flash_note(uint32_t level, uint32_t colors);
void flash_wait(void);
void glide_clear(void);
void glide_frame_begin(void);
void glide_part_begin(void);
void glide_part_end(uint32_t thing, bool only_sideways, bool in_front);
bool glide_takes_apart(void);
void glide_part_undo(void);
void glide_trail_here(void);
enum { GLIDE_EDGES = 4 };               /* top, bottom, left and right */
bool glide_edge_begin(int edge, int32_t *dx, int32_t *dy);
void glide_edge_end(int edge, uint32_t thing, bool in_front);
void glide_note(uint32_t thing, int32_t x, int32_t y, bool new);
void glide_frame_end(void);
void glide_frame_shown(void);
bool glide_draw(uint32_t *window, const uint8_t *screen, int32_t dx, int32_t dy);

/* Which thing an entry of the draw list shows, set by who adds it (sprite.c). */
void draw_list_thing(int32_t entry, uint32_t thing, bool new);
void draw_list_instead(int32_t entry, uint32_t sprite);
void draw_list_pose(int32_t entry, uint32_t sprite, uint32_t flags);
