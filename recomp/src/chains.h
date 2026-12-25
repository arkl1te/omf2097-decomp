/* Flail's chains, which the window lets swing, fall and lie on the ground when it is held or falls (chains.c). Not part of the original. */
#pragma once
#include "guest.h"

/* A chain is a row of links with an arrowhead at its end. A node is where two of them meet; the first one is at the ball that the chain hangs from. */
enum { LINKS = 14, HEAD = LINKS /* the arrowhead begins at this node, */, TIP /* and ends at this one */, NODES };
#define CHAIN_LENGTH 66.0               /* pixels, without the arrowhead, as in the poses that show it from the side */
#define HEAD_LENGTH 10.0
#define TALL 1.2                        /* a pixel is so many times as high as it is wide: y is stretched by this for the nodes */

/* for the robots (animate.c, particles.c) */
void chains_clear(void);
void chains_robot(gptr har, int32_t x, int32_t y, uint32_t flags);
void chains_frame_shown(bool goes_on);
gptr chains_with_shadow(uint32_t side, gptr pose);

/* for the picture that is put together from its parts (glide.c) */
/* A part of the frame's picture: colours, and 0 in `solid` where there is nothing. */
struct chains_picture { const uint8_t *colors, *solid; int32_t x, y, width, height; };
bool chains_picture(uint32_t thing, bool in_front, double part, struct chains_picture *result);
