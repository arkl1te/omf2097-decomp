/* The fence of the Power Plant, for sparks and scrap: they fly through its holes, or hit its posts and chains (fence.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Something that flies: its place as in `struct room` (particles.c), y as on the screen, and its speed. */
struct flying { double x, y, z, speed_x, speed_y, speed_z; };

void fence_prepare(void);
bool fence_there(void);
void fence_keep_in(struct flying *f, double radius);
void fence_meet(struct flying *f, double from_x, double from_y, double from_z, double radius);
bool fence_outside(double x, double y, double z);
bool fence_hides(int32_t x, int32_t y);
