/* Layouts of game data structures, as offsets into guest memory. Filled in as they are understood. */
#pragma once

/* The screen object (g_screen): back buffer, palettes and colour-remap tables. */
enum {
    SCREEN_COLOR_LIGHT = 0x0001,    /* byte: highlight colour for bevelled boxes */
    SCREEN_COLOR_DARK = 0x0004,     /* byte: shadow colour */
    SCREEN_FRAMES = 0x0008,         /* uint32: frames of the fight, or since the frame rate is shown */
    SCREEN_WORK_FIRST = 0x0010,     /* byte: first working palette entry to upload */
    SCREEN_WORK_COUNT = 0x0011,     /* byte: how many */
    SCREEN_STATE = 0x0016,          /* uint16: bit 3 working palette in use */
    SCREEN_LEVEL = 0x001A,          /* byte: brightness last set with palette_set_level (0..63) */
    SCREEN_LUMINANCE = 0x091F,      /* 256 bytes: grey level of each palette entry */
    SCREEN_REMAP = 0x0B1F,          /* 256-byte colour translation tables, one after another */
    SCREEN_PALETTE = 0x1A1F,        /* reference palette, 256 x 6-bit RGB */
    SCREEN_PALETTE_SHOWN = 0x1D1F,  /* palette as last programmed (after brightness changes) */
    SCREEN_PALETTE_WORK = 0x201F,   /* palette of the current frame, with tints and fades */
    SCREEN_PALETTE_KEPT = 0x2328,   /* the robots' palette, put aside while the menu's is still shown */
    SCREEN_PIXELS = 0x2928,         /* gptr: back buffer, SCREEN_PITCH bytes per row */
    SCREEN_PIXELS2 = 0x292C,        /* gptr: second buffer, target of screen_copy_rect */
    SCREEN_WIDTH = 0x293C,          /* int16 */
    SCREEN_HEIGHT = 0x293E,         /* int16 */
    SCREEN_CLIP_X0 = 0x2940,        /* int16 clip rectangle */
    SCREEN_CLIP_Y0 = 0x2942,
    SCREEN_CLIP_X1 = 0x2944,
    SCREEN_CLIP_Y1 = 0x2946,
    SCREEN_PITCH = 320,
};

/* A sprite record: RLE pixel data and its size. */
enum {
    SPRITE_DATA = 0x00,             /* gptr */
    SPRITE_SIZE = 0x04,             /* int16: bytes of data */
    SPRITE_X = 0x06,                /* int16: origin */
    SPRITE_Y = 0x08,                /* int16 */
    SPRITE_WIDTH = 0x0A,            /* int16 */
    SPRITE_HEIGHT = 0x0C,           /* int16 */
    SPRITE_FLAG_E = 0x0E,
    SPRITE_SHARED = 0x0F,           /* nonzero: data is not owned, do not free */
};

/* Menu key codes stored in a menu input record (alongside plain ASCII 32..126). */
enum {
    KEY_ESCAPE = 0xE0, KEY_ENTER = 0xCA, KEY_UP = 0xCB, KEY_PAGE_UP = 0xCC, KEY_RIGHT = 0xCD, KEY_PAGE_DOWN = 0xCE,
    KEY_DOWN = 0xCF, KEY_END = 0xD0, KEY_LEFT = 0xD1, KEY_HOME = 0xD2, KEY_F1 = 0xD3, /* .. KEY_F10 = 0xDC */
    KEY_TAB = 0xDD, KEY_INSERT = 0xDE, KEY_DELETE = 0xDF, KEY_BACKSPACE = 0xE1,
};
