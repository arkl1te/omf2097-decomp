/* The walls of the Stadium, and what they reflect (steel.c, for mirrors.c). */
#pragma once
#include <stdint.h>

void steel_begin(const uint8_t *picture);
void steel_reflect(const uint8_t *colors);
const uint32_t *steel_row(int32_t v);
