/* The clouds of the Desert, which drift (clouds.c, for wind.c). */
#pragma once
#include <stdint.h>

enum { CLOUD_ROWS = 100 };              /* the sky ends above that */

void clouds_begin(const uint8_t *picture, const uint8_t *skyline);
const float *clouds_at(double seconds, int32_t way);
