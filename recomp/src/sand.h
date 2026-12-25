/* Marks in the sand of the Desert (sand.c). */
#pragma once
#include "guest.h"

/* for the fight */
void sand_begin(void);
void sand_stop(void);
void sand_time_goes_by(void);

/* for what leaves marks. Places on the ground are as in particles.c: x from the middle of the screen, z behind the robots */
void sand_robot(gptr har, gptr sprite, int32_t x, int32_t y);
void sand_hit(double x, double z, double speed);
void sand_heap(double x, double z, double radius, double high);
void sand_object(gptr o);
void sand_explosion(int32_t x, int32_t y);

/* for the picture */
void sand_draw(void);
