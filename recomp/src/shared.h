/* Helpers and structure fields used by several of the hand-written source files. */
#pragma once

/* A screen (g_buttons): 50 buttons of 0x1F8 bytes, then 200 arena objects of 0x44 bytes. The fields
   sit at the end of each button and object. */
#define BACKDROP_SIZE 0x991C
#define BUTTONS 50
#define SCREEN_FILE_WIDTH 0x0E      /* int16, of a screen: the size of its background */
#define SCREEN_FILE_HEIGHT 0x10
#define SCREEN_SOUNDS 0x16C         /* uint8 [30], of a screen: the sounds it uses, by their number there */
#define SCREEN_SKIPS 0x122          /* uint8 [50], of a screen, 1: this button isn't loaded from its file */
#define ARENA_FLAGS 0x120           /* uint8, of a screen: bit 1 nothing in it moves; bits 3..6 hazards */
#define BUTTON(list, i) ((list) + (uint32_t)(i) * 0x1F8)
enum {
    BTN_X = 0x18C,              /* int16 */
    BTN_Y = 0x18E,
    BTN_SPRITE_COUNT = 0x196,   /* uint8 */
    BTN_SPRITES = 0x198,        /* sprites of the button's animation, 0x10 bytes each */
    BTN_SCRIPT = 0x328,         /* gptr */
    BTN_START_FRAME = 0x354,    /* int16: its last frame, or the one it starts at */
    BTN_SLIDE_X = 0x358,        /* int16 [4]: the ticks and places a slide goes from and to, see tag_slide in anim.c */
    BTN_STYLE = 0x368,          /* bit 6: loaded, can be started */
    BTN_TEXT = 0x370,           /* gptr */
    BTN_FRAME = 0x374,          /* uint16: animation frame of the highlight */
    BTN_KIND = 0x37A,           /* uint16: 0 = inactive */
    BTN_GROUP = 0x37C,          /* uint8: 0 = not part of a radio group */
    BTN_FLAGS = 0x380,          /* bit 0: highlighted or running */
};
#define ARENA_OBJECTS 200
#define ARENA_OBJECT(a, i) ((a) + (uint32_t)(i) * 0x44)
enum {
    OBJ_FLAGS = 0x6426,         /* bit 0: active */
    OBJ_KIND = 0x642A,          /* uint16, kind in bits 6..13 */
    OBJ_OWNER = 0x6430,
    OBJ_FRAME = 0x6438,         /* uint16: frame of its script */
};

/* The controls object (g_controls): two gameport joysticks. */
enum {
    CTL_BUTTONS = 0x432,        /* uint8, bits 0 and 1: a button of either player is pressed */
    CTL_JOY_A = 0x438, CTL_JOY_B = 0x468,      /* joystick records (JOY_*) */
    CTL_JOY_A_ENABLED = 0x458, CTL_JOY_A_TIMEOUTS = 0x45A,
    CTL_JOY_B_ENABLED = 0x488, CTL_JOY_B_TIMEOUTS = 0x48A,
};
enum {
    JOY_LAST_X = 0x01, JOY_LAST_Y = 0x02, JOY_MAX_X = 0x03, JOY_MAX_Y = 0x04,
    JOY_STATE = 0x08,           /* dword: buttons in bits 0-1, direction code in bits 4-7 */
    JOY_X = 0x0C, JOY_Y = 0x10, JOY_CENTER = 0x14, JOY_READ_TICK = 0x1C, JOY_FRESH = 0x21,
};

/* A menu item (0x18 bytes). */
enum {
    ITEM_SAVED = 0x00,          /* gptr: saved background, see saved_rect_create */
    ITEM_X0 = 0x04,             /* int16 */
    ITEM_X1 = 0x06,
    ITEM_Y0 = 0x08,
    ITEM_Y1 = 0x0A,
    ITEM_TEXT = 0x0C,           /* gptr */
    ITEM_STATE = 0x10,          /* uint16: 8 = selected, 9 = not */
    ITEM_FLAGS = 0x12,          /* uint16: bit 0 selectable, bit 1 tinted, bit 2 redraw, bits 4..7 type */
    ITEM_HOTKEY = 0x14,         /* byte: position (from 1) of the letter shown highlighted, 0 = none */
    ITEM_SIZE = 0x18,
};
#define MENU_ITEMS 40
#define MENU_SIZE (4 + 4 * MENU_ITEMS)      /* a menu: the selected index (int16), then the item pointers */
#define MENU_TEXTS 0x2B                     /* size of an entry of g_menu_strings */
#define MENU_LABEL 38                       /* and of one of menu_list */

#define SETTINGS_SIZE 0x128                 /* SETUP.CFG: the variables from g_settings_speed on */
#define PALETTE_SIZE 0x300
#define FRAME_SIZE 0xFA00                   /* 320 x 200 */

void menu_item_present(gptr item);          /* buttons.c */
bool menu_list(const char *title, const char (*labels)[MENU_LABEL], int32_t count, int32_t *chosen, uint32_t callback);
extern bool menu_stays;
extern uint32_t menu_mouse_settings;

uint16_t bios_keybrd(uint8_t cmd);          /* input.c */
void bios_keys_drop(void);

uint32_t text_input_as(bool field, gptr font, gptr text, int32_t x, int32_t y, int32_t size, uint32_t color, uint32_t background,
                       uint32_t callback);  /* typing.c */

/* scenes.c */
void backdrop_replace(uint32_t line, gptr file);
void backdrop_load(gptr name);
void scene_draw(uint32_t time, uint32_t step);

/* sprite.c */
void sprite_from_pixels(gptr sprite, const uint8_t *pixels, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t height);
bool sprite_with_picture(gptr sprite, uint32_t room, gptr other, const uint8_t *pixels, int32_t pitch, int32_t x, int32_t y, int32_t width, int32_t height);
void sprite_to_pixels(gptr sprite, int32_t x, int32_t y, uint8_t colors[200][SCREEN_PITCH]);

/* random.c: for screen_animate, chances that don't repeat */
extern bool lasting_chances;
void lasting_chances_begin(void);
void lasting_chances_end(void);
uint32_t lasting_below(uint32_t n);

gptr file_read(gptr name, uint32_t *size);  /* icepit.c */

void inputs_make_different(void);           /* setup.c */

gptr new_object(uint32_t size, gptr (*init)(gptr));      /* main.c */

extern bool drawing_fight;                  /* objects.c */
bool is_particle(gptr address);
bool object_is_particle(gptr screen, gptr o);
void object_cost(gptr screen, gptr o, uint32_t instructions);

void cell_mark(uint32_t cell);              /* screen.c */
void palette_work_set(gptr screen, uint32_t first, uint32_t count, const uint8_t (*colors)[3]);
bool palette_work_active(gptr screen);

void wait_let_go(void);                     /* input.c */
bool anything_held(void);

/* Forget the drawings of the last frame, for a new screen. */
static inline void draw_list_clear(void) { memset(mem + U32(g_anim_table) + 0x0C, 0, 0x4830); }
