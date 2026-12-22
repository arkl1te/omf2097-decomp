#include <stdlib.h>
#include <SDL3/SDL.h>
#include "omf_ico.h"
static SDL_Window *window;
static void set_window_icon(void) {
    const unsigned char *ico = OMF_ICO;
    if (OMF_ICO_len < 22 || ico[2] != 1 || ico[4] == 0) return;
    const unsigned char *bmp = ico + (ico[18] | ico[19] << 8 | ico[20] << 16 | (unsigned)ico[21] << 24);
    int hsize = bmp[0] | bmp[1] << 8;
    int w = bmp[4] | bmp[5] << 8, h = (bmp[8] | bmp[9] << 8) / 2, bpp = bmp[14];
    if (bpp != 1 && bpp != 4 && bpp != 8) return;
    const unsigned char *pal = bmp + hsize;
    const unsigned char *xor_ = pal + 4 * (1 << bpp);
    const unsigned char *and_ = xor_ + ((w * bpp + 31) / 32) * 4 * h;
    int xstride = ((w * bpp + 31) / 32) * 4, astride = ((w + 31) / 32) * 4;
    if (and_ + astride * h > ico + OMF_ICO_len) return;
    SDL_Surface *surf = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
    if (!surf) return;
    for (int y = 0; y < h; y++) {
        const unsigned char *xr = xor_ + (h - 1 - y) * xstride, *ar = and_ + (h - 1 - y) * astride;
        unsigned char *out = (unsigned char *)surf->pixels + y * surf->pitch;
        for (int x = 0; x < w; x++) {
            int bit = x * bpp, idx = (xr[bit / 8] >> (8 - bpp - bit % 8)) & ((1 << bpp) - 1);
            const unsigned char *c = pal + 4 * idx;
            out[4 * x + 0] = c[2];
            out[4 * x + 1] = c[1];
            out[4 * x + 2] = c[0];
            out[4 * x + 3] = (ar[x / 8] >> (7 - x % 8)) & 1 ? 0 : 255;
        }
    }
    SDL_SaveBMP(surf, getenv("OUT"));
    SDL_DestroySurface(surf);
}
int main(void){set_window_icon();return 0;}
