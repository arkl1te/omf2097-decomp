/* Robots that get hot before they explode (heat.c). */
#pragma once
#include "guest.h"

void heat_clear(void);
void heat_robots(void);
double heat_of_color(uint32_t color);
