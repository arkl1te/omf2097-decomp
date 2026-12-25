/* Host side: load MASTER.DAT, set up the DOS/4GW start state, SDL3 + OpenGL presentation and input. */
#include <SDL3/SDL.h>
#include <dirent.h>
#include <epoxy/gl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "omf_ico.h"

#include "../src/dents.h"
#include "../src/glow.h"
#include "../src/mouse.h"
#include "../src/particles.h"
#include "../src/presence.h"
#include "bloom.h"
#include "os.h"
#include "runtime.h"
#include "symbols.h"

extern const uint64_t guest_code_hash;

static int headless;
static bool presence;                                   /* Discord shows what is played */
static SDL_Window *window;
static SDL_GLContext glctx;
static GLuint tex, layer_tex, layer_light_tex, prog, vao;
static bool halos;                                      /* the graphics driver can draw them */
static uint8_t frame_rgba[640 * 480 * 4];
/* What is drawn over the game's picture, with more pixels: sparks and scrap (src/particles.c). */
enum { LAYER_WIDTH = 320 * PARTICLE_SCALE, LAYER_HEIGHT = 200 * PARTICLE_SCALE };
static uint32_t layer[LAYER_WIDTH * LAYER_HEIGHT];
static int32_t layer_top, layer_bottom;                 /* rows that aren't empty */
static uint64_t start_ns;
static const char *dump_dir;
static int dump_every = 35, frame_no;
static bool dump_window;                                /* what the window shows, not the game's picture */

uint64_t host_elapsed_ms(void) { return (now_ns() - start_ns) / 1000000; }

void logmsg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[%7.3f] ", (now_ns() - start_ns) / 1e9);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}

void fatal(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "FATAL: ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    if (!headless) {
        char msg[1024];
        va_start(ap, fmt);
        vsnprintf(msg, sizeof msg, fmt, ap);
        va_end(ap);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "One Must Fall 2097", msg, window);
    }
    if (!mem) exit(70);
    fprintf(stderr, "  EAX=%08x EBX=%08x ECX=%08x EDX=%08x ESI=%08x EDI=%08x EBP=%08x ESP=%08x\n",
            EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP);
    fprintf(stderr, "  stack:");
    for (int i = 0; i < 12; i++) fprintf(stderr, " %08x", RD32(ESP + 4 * i));
    fputc('\n', stderr);
    exit(70);
}

/* ---- LE loader (same algorithm as tools/le_flatten.py) ------------------------- */
static uint32_t u32(const uint8_t *d, size_t off) { return d[off] | d[off + 1] << 8 | d[off + 2] << 16 | (uint32_t)d[off + 3] << 24; }
static uint16_t u16(const uint8_t *d, size_t off) { return (uint16_t)(d[off] | d[off + 1] << 8); }

static void load_le(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) fatal("cannot open %s", path);
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)n);
    if (fread(d, 1, (size_t)n, f) != (size_t)n) fatal("short read on %s", path);
    fclose(f);
    uint32_t le = u32(d, 0x3C);
    if (d[le] != 'L' || d[le + 1] != 'E') fatal("%s is not an LE executable", path);
#define H(off) u32(d, le + (off))
    uint32_t num_pages = H(0x14), page_size = H(0x28), last_page = H(0x2C);
    uint32_t objtab = le + H(0x40), nobj = H(0x44), pagemap = le + H(0x48);
    uint32_t fixpage = le + H(0x68), fixrec = le + H(0x6C), data_pages = H(0x80);
    uint32_t obase[8], page_lin[1024] = {0};
    for (uint32_t i = 0; i < nobj && i < 8; i++) {
        uint32_t o = objtab + 24 * i;
        uint32_t vsize = u32(d, o), base = u32(d, o + 4), pidx = u32(d, o + 12), np = u32(d, o + 16);
        obase[i] = base;
        for (uint32_t k = 0; k < np; k++) {
            uint32_t logical = pidx + k, lin = base + k * page_size;
            page_lin[logical] = lin;
            const uint8_t *e = d + pagemap + 4 * (logical - 1);
            uint32_t phys = (uint32_t)e[0] << 16 | e[1] << 8 | e[2];
            uint32_t size = phys == num_pages ? last_page : page_size;
            if (lin + size > base + vsize) size = base + vsize - lin;
            memcpy(mem + lin, d + data_pages + (phys - 1) * page_size, size);
        }
    }
    for (uint32_t logical = 1; logical <= num_pages; logical++) {
        uint32_t p = fixrec + u32(d, fixpage + 4 * (logical - 1)), end = fixrec + u32(d, fixpage + 4 * logical);
        while (p < end) {
            uint8_t src = d[p], flg = d[p + 1];
            p += 2;
            int count = 1;
            int16_t one = 0;
            if (src & 0x10) count = d[p++];
            else { one = (int16_t)u16(d, p); p += 2; }
            uint32_t tobj;
            if (flg & 0x40) { tobj = u16(d, p); p += 2; } else tobj = d[p++];
            uint32_t toff = 0;
            if ((src & 0x0F) != 0x02) {
                if (flg & 0x10) { toff = u32(d, p); p += 4; } else { toff = u16(d, p); p += 2; }
            }
            if (flg & 0x04) {
                if (flg & 0x20) { toff += u32(d, p); p += 4; } else { toff += u16(d, p); p += 2; }
            }
            uint32_t target = obase[tobj - 1] + toff;
            for (int i = 0; i < count; i++) {
                int16_t so = (src & 0x10) ? (int16_t)u16(d, p + 2 * i) : one;
                uint32_t lin = page_lin[logical] + (uint32_t)(int32_t)so;
                if ((src & 0x0F) == 0x07) WR32(lin, target);
                else if ((src & 0x0F) != 0x02) fatal("unsupported LE fixup type %x", src & 0x0F);
            }
            if (src & 0x10) p += 2 * count;
        }
    }
    uint32_t code_lo = obase[0], code_hi = obase[0] + u32(d, objtab);
#undef H
    uint64_t h = 1469598103934665603ull;
    for (uint32_t a = code_lo; a < code_hi; a++) { h ^= mem[a]; h *= 1099511628211ull; }
    if (h != guest_code_hash)
        fatal("%s does not match the version this build was recompiled from (code hash %016llx)", path,
              (unsigned long long)h);
    free(d);
}

/* ---- video ------------------------------------------------------------------- */
static const char *vs_src =
    "#version 330 core\n"
    "out vec2 uv;\n"
    "void main() {\n"
    "  vec2 p = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1));\n"
    "  uv = vec2(p.x, 1.0 - p.y);\n"
    "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
    "}\n";
static const char *fs_src =
    "#version 330 core\n"
    "in vec2 uv;\n"
    "out vec4 color;\n"
    "uniform sampler2D frame;\n"
    "uniform vec2 scale;\n"
    "void main() { color = texture(frame, uv * scale); }\n";

static GLuint compile(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetShaderInfoLog(s, sizeof buf, NULL, buf);
        fatal("shader: %s", buf);
    }
    return s;
}

GLuint gl_program(const char *vertex, const char *fragment) {
    GLuint p = glCreateProgram();
    glAttachShader(p, compile(GL_VERTEX_SHADER, vertex));
    glAttachShader(p, compile(GL_FRAGMENT_SHADER, fragment));
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetProgramInfoLog(p, sizeof buf, NULL, buf);
        fatal("shader program: %s", buf);
    }
    return p;
}

/* Decode the embedded OMF.ICO (palettized BMP payload + AND mask) and use it as the window icon. */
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
    SDL_SetWindowIcon(window, surf);
    SDL_DestroySurface(surf);
}

/* SDL_VIDEO_DRIVER=offscreen or dummy, for tests. */
static bool window_is_unseen(void) {
    const char *driver = SDL_GetCurrentVideoDriver();
    return !driver || !strcmp(driver, "offscreen") || !strcmp(driver, "dummy");
}

static void video_init(void) {
    if (headless) return;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) fatal("SDL_Init: %s", SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window = SDL_CreateWindow("One Must Fall: 2097 - Enhanced", 1280, 960, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window) fatal("SDL_CreateWindow: %s", SDL_GetError());
    set_window_icon();
    glctx = SDL_GL_CreateContext(window);
    if (!glctx) fatal("SDL_GL_CreateContext: %s", SDL_GetError());
    SDL_GL_SetSwapInterval(0);
    prog = gl_program(vs_src, fs_src);
    glGenVertexArrays(1, &vao);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 640, 480, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenTextures(1, &layer_tex);
    glBindTexture(GL_TEXTURE_2D, layer_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, LAYER_WIDTH, LAYER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, layer);
    glGenTextures(1, &layer_light_tex);
    glBindTexture(GL_TEXTURE_2D, layer_light_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, LAYER_WIDTH, LAYER_HEIGHT, 0, GL_RED, GL_UNSIGNED_BYTE, glow_layer);
    halos = bloom_start();
}

/* Draw the layer anew. Returns whether there is anything in it, and in `from` and `to` the rows that have changed. */
static bool layer_draw(int32_t *from, int32_t *to) {
    int32_t old_top = layer_top, old_bottom = layer_bottom;
    memset(layer + layer_top * LAYER_WIDTH, 0, (size_t)(layer_bottom - layer_top) * LAYER_WIDTH * sizeof *layer);
    memset(glow_layer + layer_top * LAYER_WIDTH, 0, (size_t)(layer_bottom - layer_top) * LAYER_WIDTH);
    layer_top = layer_bottom = 0;
    if (vga_mode() == 0x13 && !particles_draw(layer, vga_origin(), &layer_top, &layer_bottom)) layer_top = layer_bottom = 0;
    bool any = layer_top < layer_bottom, had = old_top < old_bottom;
    *from = !had || (any && layer_top < old_top) ? layer_top : old_top;
    *to = !had || (any && layer_bottom > old_bottom) ? layer_bottom : old_bottom;
    return any;
}

/* Put the halos around what shines in glow_layer into a picture of the layer's size, as the window would show them. */
void host_halos(uint32_t *picture) {
    static GLuint result, target;
    bool shines = false;
    for (size_t i = 0; i < sizeof glow_layer && !shines; i++) shines = glow_layer[i];
    if (headless || !halos || !shines || glow_level() == GLOW_OFF) return;
    if (!target) {
        glGenTextures(1, &result);
        glBindTexture(GL_TEXTURE_2D, result);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, LAYER_WIDTH, LAYER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glGenFramebuffers(1, &target);
        glBindFramebuffer(GL_FRAMEBUFFER, target);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, result, 0);
    }
    glBindVertexArray(vao);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, layer_light_tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LAYER_WIDTH, LAYER_HEIGHT, GL_RED, GL_UNSIGNED_BYTE, glow_layer);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, layer_tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LAYER_WIDTH, LAYER_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, picture);
    struct bloom_picture whole = {tex, layer_tex, layer_light_tex, 1, 1, true};         /* the layer covers all of the frame */
    bloom_draw(&whole, glow_level(), 0, target, 0, 0, LAYER_WIDTH, LAYER_HEIGHT);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, LAYER_WIDTH, LAYER_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, picture);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    for (int32_t y = 0; y < LAYER_HEIGHT / 2; y++)                                      /* it comes from the bottom up */
        for (int32_t x = 0; x < LAYER_WIDTH; x++) {
            uint32_t *a = &picture[y * LAYER_WIDTH + x], *b = &picture[(LAYER_HEIGHT - 1 - y) * LAYER_WIDTH + x], t = *a;
            *a = *b, *b = t;
        }
    layer_top = 0, layer_bottom = LAYER_HEIGHT;         /* the window needs its own in all of them again */
}

/* The layer in the game's resolution, for dumped frames. */
static void layer_mix(int w, int h) {
    int32_t from, to;
    if (w != 320 || h != 200 || !layer_draw(&from, &to)) return;
    for (int i = 0; i < w * h; i++) {
        uint32_t c = layer[(i / w * PARTICLE_SCALE + PARTICLE_SCALE / 2) * LAYER_WIDTH + i % w * PARTICLE_SCALE + PARTICLE_SCALE / 2];
        for (int k = 0; k < 3; k++) frame_rgba[4 * i + k] = (uint8_t)((c >> 8 * k & 0xFF) + frame_rgba[4 * i + k] * (255 - (c >> 24)) / 255);
    }
}

/* What has just been drawn into the window, for tests. */
static void dump_drawn(int w, int h) {
    char path[1024];
    snprintf(path, sizeof path, "%s/window_%05d.ppm", dump_dir, frame_no);
    uint8_t *pixels = malloc((size_t)w * (size_t)h * 3);
    FILE *f = pixels ? fopen(path, "wb") : NULL;
    if (f) {
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (int y = h - 1; y >= 0; y--) fwrite(pixels + (size_t)y * (size_t)w * 3, 1, (size_t)w * 3, f);
        fclose(f);
    }
    free(pixels);
}

static void dump_frame(int w, int h) {
    char path[1024];
    snprintf(path, sizeof path, "%s/frame_%05d.ppm", dump_dir, frame_no);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) fwrite(frame_rgba + 4 * i, 1, 3, f);
    fclose(f);
}

/* 320x200 has non-square pixels: show it at 4:3, in the middle of an area of ww x wh. */
static void picture_place(int ww, int wh, int *x, int *y, int *width, int *height) {
    *width = ww;
    *height = ww * 3 / 4;
    if (*height > wh) { *height = wh; *width = wh * 4 / 3; }
    *x = (ww - *width) / 2;
    *y = (wh - *height) / 2;
}

/* ---- mouse ------------------------------------------------------------------- */
struct mouse_state mouse_state;
static uint64_t mouse_wanted_at, mouse_moved_at;        /* ms, 0 = never */

void host_mouse_wanted(void) { mouse_wanted_at = host_elapsed_ms(); }

static void mouse_move(float x, float y) {
    if (x == mouse_state.x && y == mouse_state.y) return;
    mouse_state.x = x;
    mouse_state.y = y;
    mouse_state.moves++;
    mouse_moved_at = host_elapsed_ms();
}

enum mouse_action { MOUSE_MOVE, MOUSE_LEFT, MOUSE_LEFT_UP, MOUSE_RIGHT, MOUSE_WHEEL_UP, MOUSE_WHEEL_DOWN };

static void mouse_act(enum mouse_action action) {
    struct mouse_state *m = &mouse_state;
    if (action == MOUSE_LEFT_UP) m->held = false;
    if (action == MOUSE_MOVE || action == MOUSE_LEFT_UP) return;
    if (action == MOUSE_LEFT) {
        m->held = m->left = true;
        m->press_x = m->x;
        m->press_y = m->y;
    }
    if (action == MOUSE_RIGHT) m->right = true;
    if (action == MOUSE_LEFT || action == MOUSE_RIGHT) m->click_x = m->x, m->click_y = m->y;
    if (action == MOUSE_WHEEL_UP) m->wheel++;
    if (action == MOUSE_WHEEL_DOWN) m->wheel--;
    m->at = mouse_moved_at = host_elapsed_ms();
}

/* From the window's coordinates to the game's pixels. */
static void mouse_move_in_window(float x, float y) {
    int ww, wh, left, top, width, height;
    SDL_GetWindowSize(window, &ww, &wh);
    picture_place(ww, wh, &left, &top, &width, &height);
    if (width > 0 && height > 0) mouse_move((x - (float)left) * 320 / (float)width, (y - (float)top) * 200 / (float)height);
}

static void mouse_event(const SDL_Event *e) {
    static float wheel;                                 /* what isn't a whole step yet */
    if (e->type == SDL_EVENT_MOUSE_MOTION) mouse_move_in_window(e->motion.x, e->motion.y);
    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN || e->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        bool down = e->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        mouse_move_in_window(e->button.x, e->button.y);
        if (e->button.button == SDL_BUTTON_LEFT) mouse_act(down ? MOUSE_LEFT : MOUSE_LEFT_UP);
        if (e->button.button == SDL_BUTTON_RIGHT && down) mouse_act(MOUSE_RIGHT);
    }
    if (e->type == SDL_EVENT_MOUSE_WHEEL)
        for (wheel += e->wheel.y; wheel >= 1 || wheel <= -1; wheel += wheel > 0 ? -1 : 1) mouse_act(wheel > 0 ? MOUSE_WHEEL_UP : MOUSE_WHEEL_DOWN);
    if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST) mouse_act(MOUSE_LEFT_UP);       /* it may be let go elsewhere */
}

/* The cursor: an arrow in the colours of the game's menus, in pixels about half as big as the game's. */
static SDL_Cursor *cursor_create(int scale) {
    static const char *const shape[] = {
        "#           ", "##          ", "#a#         ", "#aa#        ", "#aaa#       ", "#aaab#      ", "#aaabb#     ", "#aabbb.#    ",
        "#abbb..c#   ", "#bbb..ccc#  ", "#bb..c##### ", "#b.#.c#     ", "#.# #.c#    ", "##  #.c#    ", "#    #cc#   ", "     #cc#   ", "      ##    ",
    };
    enum { WIDTH = 12, HEIGHT = sizeof shape / sizeof shape[0] };
    static const struct { char letter; uint32_t rgba; } colors[] = {        /* the bytes are R, G, B, A in memory */
        {'#', 0xFF200800}, {'a', 0xFFFFFFFF}, {'b', 0xFFF5E6B8}, {'.', 0xFFDCC06C}, {'c', 0xFFC08C30},
    };
    SDL_Surface *surface = SDL_CreateSurface(WIDTH * scale, HEIGHT * scale, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return NULL;
    for (int y = 0; y < surface->h; y++)
        for (int x = 0; x < surface->w; x++) {
            uint32_t color = 0;
            for (size_t i = 0; i < sizeof colors / sizeof colors[0]; i++)
                if (colors[i].letter == shape[y / scale][x / scale]) color = colors[i].rgba;
            memcpy((uint8_t *)surface->pixels + y * surface->pitch + 4 * x, &color, 4);
        }
    SDL_Cursor *cursor = SDL_CreateColorCursor(surface, 0, 0);
    SDL_DestroySurface(surface);
    return cursor;
}

/* Show the cursor only while the game asks for the mouse, and not after a key or when it has long been still. */
static void cursor_update(void) {
    enum { WANTED_FOR = 1000, STILL_FOR = 5000 };
    static SDL_Cursor *cursor;
    static int cursor_scale, shown = -1;
    uint64_t now = host_elapsed_ms();
    bool show = mouse_wanted_at && now - mouse_wanted_at < WANTED_FOR && mouse_moved_at && now - mouse_moved_at < STILL_FOR;
    int ww, wh, x, y, width, height;
    SDL_GetWindowSize(window, &ww, &wh);
    picture_place(ww, wh, &x, &y, &width, &height);
    int scale = (width + 320) / 640;
    if (scale < 1) scale = 1;
    if (scale != cursor_scale) {
        SDL_Cursor *old = cursor;
        cursor_scale = scale;
        cursor = cursor_create(scale);
        if (cursor) SDL_SetCursor(cursor);              /* without one the system's stays */
        if (old) SDL_DestroyCursor(old);
    }
    if (show == shown) return;
    shown = show;
    if (show) SDL_ShowCursor();
    else SDL_HideCursor();
}

void host_present(void) {
    int w, h;
    frame_no++;
    if (headless) {
        if (dump_dir && frame_no % dump_every == 0) {
            vga_render(frame_rgba, &w, &h);
            if (w == 320 && h == 200 && vga_mode() == 0x13) dents_show(frame_rgba, vga_origin());
            layer_mix(w, h);
            dump_frame(w, h);
        }
        return;
    }
    vga_render(frame_rgba, &w, &h);
    int32_t from, to;
    bool layered = layer_draw(&from, &to), shines = false;
    double blur = 0;
    if (w == 320 && h == 200 && vga_mode() == 0x13) dents_show(frame_rgba, vga_origin()), shines = glow_mark(frame_rgba, vga_origin()), blur = glow_flash();
    for (size_t i = (size_t)from * LAYER_WIDTH; layered && !shines && i < (size_t)to * LAYER_WIDTH; i++) shines = glow_layer[i];
    shines = (shines || blur > 0) && halos;
    int ww, wh;
    SDL_GetWindowSizeInPixels(window, &ww, &wh);
    int vx, vy, vw, vh;
    picture_place(ww, wh, &vx, &vy, &vw, &vh);
    cursor_update();
    glViewport(0, 0, ww, wh);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(vx, wh - vy - vh, vw, vh);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, frame_rgba);
    glBindVertexArray(vao);
    if (!shines) {
        glUseProgram(prog);
        glUniform1i(glGetUniformLocation(prog, "frame"), 0);
        glUniform2f(glGetUniformLocation(prog, "scale"), w / 640.0f, h / 480.0f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    if (from < to) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glBindTexture(GL_TEXTURE_2D, layer_light_tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, from, LAYER_WIDTH, to - from, GL_RED, GL_UNSIGNED_BYTE, glow_layer + from * LAYER_WIDTH);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glBindTexture(GL_TEXTURE_2D, layer_tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, from, LAYER_WIDTH, to - from, GL_RGBA, GL_UNSIGNED_BYTE, layer + from * LAYER_WIDTH);
    }
    if (shines) {
        struct bloom_picture picture = {tex, layer_tex, layer_light_tex, w / 640.0f, h / 480.0f, layered};
        bloom_draw(&picture, glow_level(), blur, 0, vx, wh - vy - vh, vw, vh);
    } else if (layered) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);    /* the colours are multiplied already */
        glUniform2f(glGetUniformLocation(prog, "scale"), 1, 1);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glDisable(GL_BLEND);
    }
    if (dump_dir && frame_no % dump_every == 0) {
        if (dump_window) {
            dump_drawn(ww, wh);
        } else {
            layer_mix(w, h);
            dump_frame(w, h);
        }
    }
    SDL_GL_SwapWindow(window);
}

/* ---- input ------------------------------------------------------------------- */
/* SDL scancode -> PC/XT set 1 scancode; values >= 0x100 need an E0 prefix. */
static int set1(SDL_Scancode s) {
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) {
        static const uint8_t letters[26] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                            0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C};
        return letters[s - SDL_SCANCODE_A];
    }
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_0) return 0x02 + (s - SDL_SCANCODE_1);
    if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F10) return 0x3B + (s - SDL_SCANCODE_F1);
    switch (s) {
    case SDL_SCANCODE_RETURN: return 0x1C;
    case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_BACKSPACE: return 0x0E;
    case SDL_SCANCODE_TAB: return 0x0F;
    case SDL_SCANCODE_SPACE: return 0x39;
    case SDL_SCANCODE_MINUS: return 0x0C;
    case SDL_SCANCODE_EQUALS: return 0x0D;
    case SDL_SCANCODE_LEFTBRACKET: return 0x1A;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1B;
    case SDL_SCANCODE_BACKSLASH: return 0x2B;
    case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_COMMA: return 0x33;
    case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35;
    case SDL_SCANCODE_CAPSLOCK: return 0x3A;
    case SDL_SCANCODE_F11: return 0x57;
    case SDL_SCANCODE_F12: return 0x58;
    case SDL_SCANCODE_LCTRL: return 0x1D;
    case SDL_SCANCODE_RCTRL: return 0x11D;
    case SDL_SCANCODE_LSHIFT: return 0x2A;
    case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_LALT: return 0x38;
    case SDL_SCANCODE_RALT: return 0x138;
    case SDL_SCANCODE_UP: return 0x148;
    case SDL_SCANCODE_DOWN: return 0x150;
    case SDL_SCANCODE_LEFT: return 0x14B;
    case SDL_SCANCODE_RIGHT: return 0x14D;
    case SDL_SCANCODE_INSERT: return 0x152;
    case SDL_SCANCODE_DELETE: return 0x153;
    case SDL_SCANCODE_HOME: return 0x147;
    case SDL_SCANCODE_END: return 0x14F;
    case SDL_SCANCODE_PAGEUP: return 0x149;
    case SDL_SCANCODE_PAGEDOWN: return 0x151;
    case SDL_SCANCODE_KP_ENTER: return 0x11C;
    case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_KP_4: return 0x4B;
    case SDL_SCANCODE_KP_6: return 0x4D;
    case SDL_SCANCODE_KP_7: return 0x47;
    case SDL_SCANCODE_KP_9: return 0x49;
    case SDL_SCANCODE_KP_1: return 0x4F;
    case SDL_SCANCODE_KP_3: return 0x51;
    case SDL_SCANCODE_KP_5: return 0x4C;
    case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_KP_PERIOD: return 0x53;
    case SDL_SCANCODE_KP_PLUS: return 0x4E;
    case SDL_SCANCODE_KP_MINUS: return 0x4A;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    default: return 0;
    }
}

static void key_event(int code, int down) { kbd_key(code, down); }

/* Scripted input for headless runs: OMF_KEYS="ms:key[:hold],..." (key is a set-1 scancode in hex,
   or a name, see key_by_name). Each entry is a press and, hold ms later
   (default 80), a release. */
static struct script_key { uint64_t at; int code; int down; } *script;
static int script_n, script_i;

static int key_by_name(const char *n) {
    struct { const char *name; int code; } names[] = {
        {"ENTER", 0x1C}, {"ESC", 0x01}, {"SPACE", 0x39}, {"UP", 0x148}, {"DOWN", 0x150},
        {"LEFT", 0x14B}, {"RIGHT", 0x14D}, {"Y", 0x15}, {"N", 0x31}, {"F1", 0x3B}, {"F10", 0x44}, {"RSHIFT", 0x36},
    };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcasecmp(n, names[i].name)) return names[i].code;
    return (int)strtol(n, NULL, 16);
}

/* In order of time, so that a key can be pressed while another one is held (Alt+R). */
static void script_add(struct script_key k) {
    int i = script_n++;
    for (; i > 0 && script[i - 1].at > k.at; i--) script[i] = script[i - 1];
    script[i] = k;
}

static void parse_script(const char *s) {
    int entries = 1;
    for (const char *p = s; *p; p++) entries += *p == ',';
    char *buf = strdup(s);
    script = calloc((size_t)entries, 2 * sizeof *script);
    if (!buf || !script) fatal("out of memory");
    char *save, *tok = strtok_r(buf, ",", &save);
    while (tok) {
        char *colon = strchr(tok, ':');
        if (colon) {
            *colon = 0;
            uint64_t at = strtoull(tok, NULL, 10) * 1000000ull, hold = 80;
            char *dur = strchr(colon + 1, ':');
            if (dur) { *dur = 0; hold = strtoull(dur + 1, NULL, 10); }
            int code = key_by_name(colon + 1);
            script_add((struct script_key){at, code, 1});
            script_add((struct script_key){at + hold * 1000000ull, code, 0});
        }
        tok = strtok_r(NULL, ",", &save);
    }
    free(buf);
}

/* The same for the mouse: OMF_MOUSE="ms:x:y[:button[:hold]],..." moves it to x, y (of 320 x 200) and presses a button: L, held
   `hold` ms (default 80), R, or U and D for the wheel. Moving it while L is held drags. */
static struct script_mouse { uint64_t at; float x, y; bool moves; enum mouse_action action; } *mouse_script;
static int mouse_script_n, mouse_script_i;

static void mouse_script_add(struct script_mouse m) {
    int i = mouse_script_n++;
    for (; i > 0 && mouse_script[i - 1].at > m.at; i--) mouse_script[i] = mouse_script[i - 1];
    mouse_script[i] = m;
}

static void parse_mouse_script(const char *s) {
    int entries = 1;
    for (const char *p = s; *p; p++) entries += *p == ',';
    mouse_script = calloc((size_t)entries, 2 * sizeof *mouse_script);
    if (!mouse_script) fatal("out of memory");
    for (; s; s = strchr(s, ','), s = s ? s + 1 : NULL) {
        unsigned long long at;
        unsigned hold = 80;
        float x, y;
        char button = 0;
        if (sscanf(s, "%llu:%f:%f:%c:%u", &at, &x, &y, &button, &hold) < 3) continue;
        enum mouse_action action = button == 'L' ? MOUSE_LEFT : button == 'R' ? MOUSE_RIGHT : button == 'U' ? MOUSE_WHEEL_UP
                                 : button == 'D' ? MOUSE_WHEEL_DOWN : MOUSE_MOVE;
        mouse_script_add((struct script_mouse){at, x, y, true, action});
        if (action == MOUSE_LEFT) mouse_script_add((struct script_mouse){at + hold, 0, 0, false, MOUSE_LEFT_UP});
    }
}

static void mouse_script_play(uint64_t ms) {
    for (; mouse_script_i < mouse_script_n && mouse_script[mouse_script_i].at <= ms; mouse_script_i++) {
        const struct script_mouse *m = &mouse_script[mouse_script_i];
        if (m->moves) mouse_move(m->x, m->y);
        mouse_act(m->action);
    }
}

/* Random input for long test runs: OMF_RANDOM_KEYS="seed:KEY KEY ..." presses one of the keys
   (naming one twice makes it twice as likely) for 60-260 ms, every 150-550 ms, once the scripted
   keys are done. */
static uint64_t random_state;
static int random_keys[64], random_key_count;

static uint32_t random_next(void) {
    random_state ^= random_state << 13, random_state ^= random_state >> 7, random_state ^= random_state << 17;
    return (uint32_t)(random_state >> 16);
}

static void parse_random_keys(const char *s) {
    char *end, buf[512], *save;
    random_state = (strtoull(s, &end, 10) + 1) * 0x9E3779B97F4A7C15ull;
    snprintf(buf, sizeof buf, "%s", *end == ':' ? end + 1 : end);
    for (char *tok = strtok_r(buf, " ", &save); tok && random_key_count < 64; tok = strtok_r(NULL, " ", &save))
        random_keys[random_key_count++] = key_by_name(tok);
}

static void random_play(uint64_t t) {
    static uint64_t release_at, press_at;
    static int held;
    if (!random_key_count || script_i < script_n) return;
    if (held && t >= release_at) { key_event(held, 0); held = 0; }
    if (held || t < press_at) return;
    held = random_keys[random_next() % (uint32_t)random_key_count];
    release_at = t + (60 + random_next() % 200) * 1000000ull;
    press_at = t + (150 + random_next() % 400) * 1000000ull;
    if (press_at < release_at) press_at = release_at;
    key_event(held, 1);
}

/* OMF_EASY_WINS=1, so that the random player also gets to the endings, prize money and the shop:
   keep the first robot at full health and, from its first move on, the second at 1, so any hit decides a
   round. (If the arena beat the second one before that, the original divides by the number of moves, 0,
   after a tournament fight.) */
static void easy_wins(void) {
    static int on = -1;
    if (on < 0) on = getenv("OMF_EASY_WINS") != NULL;
    if (!on) return;
    enum { MOVES = 0xA4, HEALTH = 0x108, HEALTH_MAX = 0x10A };        /* of a pilot; MOVES in bits 0..11 */
    uint32_t mine = RD32(g_pilot1), other = RD32(g_pilot2);
    if (mine && (int16_t)RD16(mine + HEALTH) > 0) WR16(mine + HEALTH, RD16(mine + HEALTH_MAX));
    if (mine && other && RD16(mine + MOVES) & 0xFFF && (int16_t)RD16(other + HEALTH) > 1) WR16(other + HEALTH, 1);
}

/* OMF_STATS=1: what is loaded when the game ends, to spot things that pile up. */
static void print_stats(void) {
    int samples, songs;
    masi_stats(&samples, &songs);
    logmsg("stats: %d samples, %d songs, %u KB guest memory in use, %u KB at most, %llu million instructions",
           samples, songs, heap_used() / 1024, (heap_top() - HEAP_BASE) / 1024, (unsigned long long)icount / 1000000);
}

void host_pump(void) {
    uint64_t t = now_ns() - start_ns;
    while (script_i < script_n && script[script_i].at <= t) {
        logmsg("script key %03x %s", script[script_i].code, script[script_i].down ? "down" : "up");
        key_event(script[script_i].code, script[script_i].down);
        script_i++;
    }
    mouse_script_play(t / 1000000);
    random_play(t);
    easy_wins();
    if (presence && !SELFTEST) presence_poll(t / 1000000);
    static uint64_t run_limit = (uint64_t)-1;
    static int init;
    if (!init) {
        init = 1;
        const char *r = getenv("OMF_RUN_MS");
        if (r) run_limit = strtoull(r, NULL, 10) * 1000000ull;
    }
    if (t > run_limit) { logmsg("run time limit reached"); exit(0); }
    if (headless) return;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) quit_requested = 1;
        /* Host key-repeat events are dropped: the emulated keyboard does its own typematic. */
        else if ((e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) && !e.key.repeat)
            key_event(set1(e.key.scancode), e.type == SDL_EVENT_KEY_DOWN), mouse_moved_at = 0;
        else mouse_event(&e);
    }
}

void host_idle_wait(void) { SDL_DelayNS(500000); }

/* ---- main ---------------------------------------------------------------------- */
static int find_file(const char *dir, const char *name, char *out, size_t n) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int ok = 0;
    while ((e = readdir(d)))
        if (!strcasecmp(e->d_name, name)) { snprintf(out, n, "%s/%s", dir, e->d_name); ok = 1; break; }
    closedir(d);
    return ok;
}

int main(int argc, char **argv) {
    os_start();
    start_ns = now_ns();
    const char *dir = getenv("OMF_DIR");
    char cmdline[256] = "";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--dir") && i + 1 < argc) dir = argv[++i];
        else { strncat(cmdline, " ", sizeof cmdline - strlen(cmdline) - 1);
               strncat(cmdline, argv[i], sizeof cmdline - strlen(cmdline) - 1); }
    }
    dump_dir = getenv("OMF_DUMP_DIR");
    if (getenv("OMF_DUMP_EVERY")) dump_every = atoi(getenv("OMF_DUMP_EVERY"));
    dump_window = getenv("OMF_DUMP_WINDOW") != NULL;
    if (getenv("OMF_KEYS")) parse_script(getenv("OMF_KEYS"));
    if (getenv("OMF_MOUSE")) parse_mouse_script(getenv("OMF_MOUSE"));
    if (getenv("OMF_RANDOM_KEYS")) parse_random_keys(getenv("OMF_RANDOM_KEYS"));
    if (getenv("OMF_STATS")) atexit(print_stats);
    if (getenv("OMF_TYPEMATIC")) {
        unsigned d = 500, r = 16;
        sscanf(getenv("OMF_TYPEMATIC"), "%u,%u", &d, &r);
        kbd_set_typematic(d, r);
    }
    log_dos = getenv("OMF_LOG_DOS") != NULL;
    /* FILE0001.EXE normally passes the address of its MASI parameter block. */
    snprintf(cmdline + strlen(cmdline), sizeof cmdline - strlen(cmdline), " MASI %u", MASI_BLOCK);

    if (getenv("OMF_NET")) snprintf(cmdline + strlen(cmdline), sizeof cmdline - strlen(cmdline), " !%08X", NET_BLOCK >> 4 << 16);

    headless = getenv("OMF_HEADLESS") != NULL;
    char master[1400];
    char found_dir[1200];
    if (dir) {
        if (!find_file(dir, "MASTER.DAT", master, sizeof master))
            fatal("MASTER.DAT not found in %s", dir);
    } else {
        /* No folder given (e.g. started from a file manager): look in the usual places. */
        char exe_dir[1024];
        if (!os_program_folder(exe_dir, sizeof exe_dir)) snprintf(exe_dir, sizeof exe_dir, ".");
        /* The executable of an AppImage is in an image that is only there while it runs: look next to the AppImage. */
        const char *appimage = getenv("APPIMAGE"), *mounted = getenv("APPDIR");
        if (appimage && mounted && *mounted && !strncmp(exe_dir, mounted, strlen(mounted))) {
            snprintf(exe_dir, sizeof exe_dir, "%s", appimage);
            char *slash = strrchr(exe_dir, '/');
            if (slash) *slash = 0;
        }
        const char *rel[] = {"", "/../C/OMF", "/C/OMF", "/OMF"};
        int ok = find_file(".", "MASTER.DAT", master, sizeof master);
        if (ok) snprintf(found_dir, sizeof found_dir, ".");
        for (size_t i = 0; !ok && i < sizeof rel / sizeof rel[0]; i++) {
            snprintf(found_dir, sizeof found_dir, "%s%s", exe_dir, rel[i]);
            ok = find_file(found_dir, "MASTER.DAT", master, sizeof master);
        }
        if (!ok)
            fatal("Could not find the game files (MASTER.DAT).\n\nLooked in the current folder, %s and %s/../C/OMF.\n"
                  "Start it with --dir <game folder> or set OMF_DIR.", exe_dir, exe_dir);
        dir = found_dir;
    }
    char master_path[1400];
    if (!os_absolute_path(master, master_path, sizeof master_path)) fatal("cannot resolve %s", master);
    if (chdir(dir)) fatal("cannot enter %s", dir);

    mem = os_reserve((1ull << 32) + 0x10000);
    if (!mem) fatal("cannot reserve guest address space");
    load_le(master_path);
    dos_init(".", cmdline);
#ifdef OMF_TRACE
    run_originals = getenv("OMF_ORIGINAL") != NULL;
    const char *keep = getenv("OMF_KEEP_MISTAKES");     /* tests that compare with the original need them */
    keep_mistakes = keep ? atoi(keep) : getenv("OMF_SELFTEST") || getenv("OMF_SNAP");
#endif
    io_init();
    masi_hle_init();
    fpu_init();
    video_init();
    net_driver_start();
    presence = discord_start(!headless && !window_is_unseen());

    seg_load(SEG_CS, SEL_CODE);
    seg_load(SEG_DS, SEL_DATA);
    seg_load(SEG_SS, SEL_DATA);
    seg_load(SEG_ES, SEL_PSP);
    seg_load(SEG_FS, 0);
    seg_load(SEG_GS, 0);
    ESP = guest_initial_esp;
    cpu.iflag = 1;
    logmsg("starting guest at 0x%x", guest_entry);
    PUSH32(0xFFFFFFF0u);
    jump_indirect(guest_entry);
    logmsg("guest returned to host (ret=0x%x)", cpu.ret);
    return 0;
}
