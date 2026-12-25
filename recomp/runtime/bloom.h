/* Halos around what gives off light (bloom.c). */
#pragma once
#include <epoxy/gl.h>
#include <stdbool.h>

/* The textures of a picture. The fourth value of `frame` and the only one of `layer_light` say how strongly a pixel shines, in
   steps of 1/GLOW_ONE (src/glow.h). */
struct bloom_picture {
    GLuint frame, layer, layer_light;
    float scale_x, scale_y;             /* the part of `frame` that is used */
    bool layered;                       /* `layer` lies over it */
};

GLuint gl_program(const char *vertex, const char *fragment);       /* host.c */

bool bloom_start(void);
void bloom_draw(const struct bloom_picture *p, unsigned level, double blur, GLuint target, int x, int y, int width, int height);
