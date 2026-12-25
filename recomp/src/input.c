/* mouse.cpp - keyboard layouts, the PC gameport joystick, menu input and cheat codes, rewritten
 * from the recompiled code. (Despite the source file's name there is no mouse code here.)
 *
 * Direction codes: the high nibble of a control reading is a direction, numbered clockwise from
 * up: 1 up, 2 up-right, 3 right, 4 down-right, 5 down, 6 down-left, 7 left, 8 up-left (as
 * 0x10..0x80). Bits 0 and 1 are the two buttons.
 */
#include "guest.h"
#include "mouse.h"

/* Set-1 scancodes. */
enum {
    SC_1 = 2, SC_2 = 3, SC_7 = 8, SC_9 = 10, SC_0 = 11, SC_BACKSPACE = 14, SC_E = 18, SC_R = 19, SC_I = 23, SC_O = 24, SC_P = 25,
    SC_A = 30, SC_S = 31, SC_F = 33, SC_G = 34, SC_L = 38, SC_C = 46, SC_B = 48, SC_N = 49, SC_M = 50,
    SC_ALT = 56, SC_F10 = 68, SC_HOME = 71, SC_UP = 72, SC_LEFT = 75, SC_RIGHT = 77, SC_END = 79, SC_DOWN = 80,
};

/* Cheat codes: keys held together. */
enum {
    CHEAT_OMF = 1000,          /* O M F */
    CHEAT_2097 = 1001,         /* 2 0 9 7: advanced options */
    CHEAT_QUIT = 1002,
    CHEAT_ALT_S_F = 1003,
    CHEAT_REIN = 1004,         /* R E I N */
    CHEAT_BLAM = 1005,         /* B L A M */
    CHEAT_BIG = 1006,          /* B I G + digit */
    CHEAT_ALT_C = 1007,
    CHEAT_ALT_G = 1016,
    CHEAT_P = 1017,
};

/* A menu input record. */
enum {
    MI_KEY = 0x00,             /* key accepted last poll */
    MI_NEXT = 0x04,            /* key being read now */
    MI_OWNER = 0x08,           /* byte: player the key came from */
    MI_BUTTON1_KEY = 0x434,    /* uint16: menu key for button 1 */
    MI_BUTTON2_KEY = 0x436,
};

#define KEY(sc) U8(g_key_down + (sc))
#define NET_MODE U8(g_net_mode)

static uint32_t ticks(void) { return (uint32_t)get_ticks(); }

/* Watcom's _bios_keybrd: BIOS keyboard service `cmd` (0 = read, 1 = is a key ready). */
uint16_t bios_keybrd(uint8_t cmd) {
    AH = cmd;
    cpu_int(0x16, 0);
    if (cpu.zf && (cmd & 0x0F) == 1) return 0;
    return AX;
}

/* Forget the keys typed so far, and clicks. */
void bios_keys_drop(void) {
    mouse_drop();
    while (bios_keybrd(1)) ICOUNT(18), bios_keybrd(0);
}

/* ---- gameport joystick ------------------------------------------------------------------- */

/* Time both joysticks' axes through port 0x201 and read their buttons. */
void joystick_read(gptr ctl) {
    ICOUNT(149);
    uint16_t axes_a = 0, axes_b = 0, axes = 0;
    if (U8(ctl + CTL_JOY_A_ENABLED)) {
        U16(ctl + CTL_JOY_A_TIMEOUTS) = 0;
        axes = axes_a = 1 | 2;
    }
    if (U8(ctl + CTL_JOY_B_ENABLED)) {
        axes |= 4 | 8;
        axes_b = 4 | 8;
        U16(ctl + CTL_JOY_B_TIMEOUTS) = 0;
    }
    if (!NET_MODE) cpu.iflag = 0;
    io_out8(0x201, 0xFF);                       /* start the one-shots */
    uint32_t v = io_in8(0x201);
    gptr a = ctl + CTL_JOY_A + JOY_STATE, b = ctl + CTL_JOY_B + JOY_STATE;
    U32(a) = (U32(a) & ~1u) | ((v & 0x10) == 0);          /* buttons are active low */
    U32(a) = (U32(a) & ~2u) | (((v & 0x20) == 0) << 1);
    U32(b) = (U32(b) & ~1u) | ((v & 0x40) == 0);
    U32(b) = (U32(b) & ~2u) | (((v & 0x80) == 0) << 1);

    uint32_t xa = 0, ya = 0, xb = 0, yb = 0;
    for (uint32_t i = 0;; i++) {
        if (!(v & axes)) break;
        xa += (v & 1) != 0;
        ya += (v & 2) != 0;
        xb += (v & 4) != 0;
        yb += (v & 8) != 0;
        ICOUNT(41);
        v = io_in8(0x201);
        if (i > 15000) {                         /* an axis never settled */
            if (v & axes_a) U16(ctl + CTL_JOY_A_TIMEOUTS)++;
            if (v & axes_b) U16(ctl + CTL_JOY_B_TIMEOUTS)++;
            break;
        }
    }
    if (!NET_MODE) {
        cpu.iflag = 1;
        IRQ_POLL();
        cpu.df = 0;
    }
    U32(ctl + CTL_JOY_A + JOY_X) = xa;
    U32(ctl + CTL_JOY_A + JOY_Y) = ya;
    U32(ctl + CTL_JOY_B + JOY_X) = xb;
    U8(ctl + CTL_JOY_A + JOY_FRESH) = 1;
    U8(ctl + CTL_JOY_B + JOY_FRESH) = 1;
    U32(ctl + CTL_JOY_B + JOY_Y) = yb;
    U32(ctl + CTL_JOY_A + JOY_READ_TICK) = ticks();
    U32(ctl + CTL_JOY_B + JOY_READ_TICK) = ticks();
}

/* 0, 1 or 2 for below, inside or above the middle third of the calibrated range. */
static uint8_t axis_zone(uint32_t v, uint32_t lo, uint32_t hi) { return v > hi ? 2 : v < lo ? 0 : 1; }

/* Turn a joystick's axis readings into a direction code in its JOY_STATE. */
void joystick_direction(gptr joy) {
    ICOUNT(21);
    U8(joy + JOY_MAX_X) = 0;
    U8(g_joy_retries) = 0;
    U8(joy + JOY_MAX_Y) = 0;
    for (;;) {
        U32(joy + JOY_STATE) &= 0xFFFFFF0F;
        ICOUNT(84);
        int recent = U8(joy + JOY_FRESH) && !(ticks() - 10 > U32(joy + JOY_READ_TICK)) &&
                     ticks() >= U32(joy + JOY_READ_TICK);
        if (!recent) joystick_read(U32(g_controls));
        uint32_t lo = U32(joy + JOY_CENTER) / 3, hi = U32(joy + JOY_CENTER) * 2 / 3;
        U8(joy + JOY_FRESH) = 0;
        uint8_t y = axis_zone(U32(joy + JOY_Y), lo, hi), x = axis_zone(U32(joy + JOY_X), lo, hi);
        if (NET_MODE) {
            if (x > U8(joy + JOY_MAX_X)) U8(joy + JOY_MAX_X) = x;
            if (y > U8(joy + JOY_MAX_Y)) U8(joy + JOY_MAX_Y) = y;
        }
        if (x < U8(joy + JOY_MAX_X)) x = U8(joy + JOY_MAX_X);
        if (y < U8(joy + JOY_MAX_Y)) y = U8(joy + JOY_MAX_Y);
        static const uint8_t code[3][3] = {   /* [x][y]: x 0 = left, y 0 = up */
            {0x80, 0x70, 0x60}, {0x10, 0x00, 0x50}, {0x20, 0x30, 0x40}};
        if (code[x][y]) U32(joy + JOY_STATE) = (U32(joy + JOY_STATE) & 0xFFFFFF0F) | code[x][y];
        if (NET_MODE && (int32_t)U8(g_joy_retries) < 4) {
            U8(g_joy_retries)++;
            if (x < U8(joy + JOY_LAST_X) || y < U8(joy + JOY_LAST_Y)) continue;
        }
        U8(joy + JOY_LAST_X) = x;
        U8(joy + JOY_LAST_Y) = y;
        return;
    }
}

/* ---- keyboard layouts --------------------------------------------------------------------- */

/* A layout is 10 scancodes: up, up-right, right, down-right, down, down-left, left, up-left,
   button 1, button 2. Devices 1 and 2 are the left/right keyboard layouts, 7 and 8 the custom
   ones, 3 and 4 the joysticks. */
static gptr layout_of(uint8_t device) {
    return device == 1 ? g_layout_left : device == 2 ? g_layout_right : device == 7 ? g_layout_custom1
         : device == 8 ? g_layout_custom2 : 0;
}

/* Returns buttons | direction code. */
uint32_t read_controls(gptr ctl, uint32_t device_arg) {
    ICOUNT(33);
    uint8_t device = (uint8_t)device_arg;
    int up = 0, down = 0, right = 0, left = 0;
    U8(g_cursor_key_used) = 0;
    gptr layout = layout_of(device);
    if (device == 3) {
        joystick_direction(ctl + CTL_JOY_A);
        return U32(ctl + CTL_JOY_A + JOY_STATE);
    }
    if (device == 4) {
        joystick_direction(ctl + CTL_JOY_B);
        return U32(ctl + CTL_JOY_B + JOY_STATE);
    }
    if (!layout) return 0;
    ICOUNT(116);
#define LK(i) U8(layout + (i))
    if (KEY(LK(0))) {
        up = 1;
        if (LK(0) == SC_UP) U8(g_cursor_key_used) = 1;
    } else if (KEY(LK(4))) {
        down = 1;
        if (LK(4) == SC_DOWN) U8(g_cursor_key_used) = 1;
    }
    if (KEY(LK(2))) {
        right = 1;
        if (LK(2) == SC_RIGHT) U8(g_cursor_key_used) = 1;
    } else if (KEY(LK(6))) {
        left = 1;
        if (LK(6) == SC_LEFT) U8(g_cursor_key_used) = 1;
    }
    uint32_t buttons = 0;
    if (KEY(LK(8))) buttons |= 1;
    if (KEY(LK(9))) buttons |= 2;
    if (KEY(LK(1))) return buttons | 0x20;                /* diagonal keys */
    if (KEY(LK(3))) return buttons | 0x40;
    if (KEY(LK(5))) return buttons | 0x60;
    if (KEY(LK(7))) return buttons | 0x80;
#undef LK
    if (up && right) return buttons | 0x20;
    if (up && left) return buttons | 0x80;
    if (up) return buttons | 0x10;
    if (down && left) return buttons | 0x60;
    if (down && right) return buttons | 0x40;
    if (down) return buttons | 0x50;
    if (right) return buttons | 0x30;
    if (left) return buttons | 0x70;
    return buttons;
}

/* ---- menu input ------------------------------------------------------------------------------ */

static void cheat_digit(void) {
    if (NET_MODE == 1 || U8(g_recording)) return;
    for (int i = 0; i < 9; i++)
        if (KEY(SC_1 + i)) U8(g_cheat_level) = (uint8_t)(i + 1);
    if (KEY(SC_0)) U8(g_cheat_level) = 0;
}

enum { NOBODY = 0, BOTH = 100 };                         /* `players` of menu_input_read */

/* Has the player chosen this key for a move or button? */
static bool key_is_control(gptr player, uint32_t code) {
    enum { DEVICE = 0x4E, KEYS = 10 };
    gptr layout = layout_of(U8(player + DEVICE));
    for (uint32_t i = 0; layout && i < KEYS; i++)
        if (U8(layout + i) == code) return true;
    return false;
}

/* Backspace goes back to the menu before, as Escape does. Not part of the original. It keeps its own meaning while a text is typed,
   which is read without the players' controls, and in the main menu, where Escape leads to QUIT. Fights and net_talk don't
   ask here, as they call menu_input_poll themselves. */
static bool backspace_goes_back(uint32_t players) {
    if (!FIXED || players == NOBODY || menu_stays) return false;
    return !key_is_control(U32(g_player1), SC_BACKSPACE) && !(players == BOTH && key_is_control(U32(g_player2), SC_BACKSPACE));
}
static uint32_t backspace_key = KEY_BACKSPACE;            /* what it is for menu_input_poll */

/* Turn the keyboard state and BIOS key buffer into a menu key in rec->MI_NEXT, then accept it. */
void menu_input_poll(gptr rec) {
    ICOUNT(62);
    uint32_t before = U32(rec + MI_NEXT);
    uint32_t key = 0;
    uint8_t ascii = 0;

    if (KEY(SC_O) && KEY(SC_M) && KEY(SC_F)) U32(rec + MI_NEXT) = CHEAT_OMF;
    if (KEY(SC_2) && KEY(SC_0) && KEY(SC_9) && KEY(SC_7)) U32(rec + MI_NEXT) = CHEAT_2097;
    if (KEY(SC_F10) && !FIXED) fatal_error(0x80e4e /* "" */, 0x75, 0x80e44 /* "mouse.cpp" */);
    if (KEY(SC_ALT) && KEY(SC_S) && KEY(SC_F)) U32(rec + MI_NEXT) = CHEAT_ALT_S_F;
    if (KEY(SC_R) && KEY(SC_E) && KEY(SC_I) && KEY(SC_N) && NET_MODE != 1 && !U8(g_recording))
        U32(rec + MI_NEXT) = CHEAT_REIN;
    if (KEY(SC_B) && KEY(SC_L) && KEY(SC_A) && KEY(SC_M)) U32(rec + MI_NEXT) = CHEAT_BLAM;
    if (KEY(SC_B) && KEY(SC_I) && KEY(SC_G)) U32(rec + MI_NEXT) = CHEAT_BIG;
    if (KEY(SC_ALT) && KEY(SC_C)) U32(rec + MI_NEXT) = CHEAT_ALT_C;
    if (KEY(SC_ALT) && KEY(SC_G)) U32(rec + MI_NEXT) = CHEAT_ALT_G;
    if (KEY(SC_P) && !(U8(g_replay_flags) & 2) && U8(g_pause_allowed)) U32(rec + MI_NEXT) = CHEAT_P;

    if (U8(g_bios_single_key)) {                      /* take one key from the BIOS buffer */
        if (bios_keybrd(1)) {
            key = bios_keybrd(0);
            ascii = (uint8_t)key;
        }
    } else {                                          /* drain it, keeping the last key */
        while (bios_keybrd(1)) {
            key = bios_keybrd(0);
            ascii = (uint8_t)key;
        }
    }

    if (key) {
        ICOUNT(62);
        static const struct { uint16_t bios; uint8_t menu; } map[] = {
            {0x011B, KEY_ESCAPE}, {0x4800, KEY_UP}, {0x4900, KEY_PAGE_UP}, {0x4D00, KEY_RIGHT},
            {0x5100, KEY_PAGE_DOWN}, {0x5000, KEY_DOWN},
        };
        if (key == map[0].bios) U32(rec + MI_NEXT) = map[0].menu;
        if (ascii == '\r') U32(rec + MI_NEXT) = KEY_ENTER;
        for (unsigned i = 1; i < sizeof map / sizeof map[0]; i++)
            if (key == map[i].bios) U32(rec + MI_NEXT) = map[i].menu;
        if (key == 0x4F00 || KEY(SC_END)) U32(rec + MI_NEXT) = KEY_END;
        if (key == 0x4B00 || KEY(SC_LEFT)) U32(rec + MI_NEXT) = KEY_LEFT;
        if (key == 0x4700 || KEY(SC_HOME)) U32(rec + MI_NEXT) = KEY_HOME;
        for (uint32_t f = 0; f < 10; f++)                /* F1..F10 */
            if (key == 0x3B00 + (f << 8)) U32(rec + MI_NEXT) = KEY_F1 + f;
        if (key == 0x0E08) U32(rec + MI_NEXT) = backspace_key;
        if (key == 0x0F09) U32(rec + MI_NEXT) = KEY_TAB;
        if (key == 0x5300) U32(rec + MI_NEXT) = KEY_DELETE;
        if (key == 0x5200) U32(rec + MI_NEXT) = KEY_INSERT;
        if (ascii > 31 && ascii < 127) U32(rec + MI_NEXT) = ascii;
    }

    if (before != U32(rec + MI_NEXT)) U8(rec + MI_OWNER) = U8(g_local_player);
    if (U32(rec + MI_KEY) == U32(rec + MI_NEXT)) {    /* held: report it once */
        U32(rec + MI_NEXT) = 0;
        if (key) U32(rec + MI_KEY) = 0;
        return;
    }
    if (U32(rec + MI_NEXT) && U8(rec + MI_OWNER) == U32(g_local_player)) {
        gptr msg = stack_alloc(4);                    /* tell the other side in a network game */
        U32(msg) = U16(rec + MI_NEXT);
        event_send(0x0E, U8(g_local_player), msg);
        stack_free(4);
    }
    U32(rec + MI_KEY) = U32(rec + MI_NEXT);
}

/* Apply a cheat code that was just entered. */
static void apply_cheat(gptr rec, int quit_line) {
    ICOUNT(38);
    uint32_t code = U32(rec + MI_NEXT);
    if (code == CHEAT_OMF && U8(g_cpu_level_limit) == 5) U8(g_cpu_level_limit) = 6;
    if (U32(rec + MI_NEXT) == CHEAT_2097) U8(g_advanced_mode) = 1;
    if (U32(rec + MI_NEXT) == CHEAT_QUIT) fatal_error(0x80e59 /* "" */, quit_line, 0x80e4f);
    if (U32(rec + MI_NEXT) == CHEAT_ALT_S_F) U8(g_cheat_847bd) = 1;
    if (U32(rec + MI_NEXT) == CHEAT_REIN) U8(g_cheat_8b93e) = 1;
    if (U32(rec + MI_NEXT) == CHEAT_BLAM) U8(g_cheat_87289) = 1;
    if (U32(rec + MI_NEXT) == CHEAT_BIG) cheat_digit();
    if (U32(rec + MI_NEXT) == CHEAT_ALT_C && NET_MODE == 1 && !U8(g_bios_single_key)) net_talk();
}

void menu_cheats(gptr rec) { apply_cheat(rec, 0x153); }

/* Read one player's controls into a menu key. */
static void player_menu_input(gptr rec, gptr player, int owner_on_direction) {
    ICOUNT(28);
    har_poll_input(player, 0);
    uint32_t bits = read_controls(U32(g_controls), U8(player + 0x4E));
    if (bits & 0xF0) {
        U32(rec + MI_NEXT) = U8(g_direction_menu_keys + ((bits << 24) >> 28));
        if (owner_on_direction) U8(rec + MI_OWNER) = U8(player + 0x969);
    }
    if (bits & 1) U32(rec + MI_NEXT) = U16(rec + MI_BUTTON1_KEY);
    else if (bits & 2) U32(rec + MI_NEXT) = U16(rec + MI_BUTTON2_KEY);
    else if (owner_on_direction) return;
    if (owner_on_direction || U32(rec + MI_NEXT)) U8(rec + MI_OWNER) = U8(player + 0x969);
}

/* Read menu input from the players' controls (`players`: 0 none, 1 player 1, 100 both) and the
   keyboard, or a click on a screen that doesn't look at the mouse itself. Returns the controls' current key word. */
uint16_t menu_input_read(gptr rec, uint32_t players_arg) {
    ICOUNT(76);
    uint8_t players = (uint8_t)players_arg;
    U32(rec + MI_NEXT) = 0;
    U8(rec + MI_OWNER) = 0xFF;
    if (NET_MODE != 1) U8(rec + MI_OWNER) = U8(g_local_player);
    if (U8(g_playing)) players = 0;
    if (players) {
        gptr p2 = U32(g_player2), p1 = U32(g_player1);
        if (players == 100 && (U8(p2 + 0x969) == U32(g_local_player) || NET_MODE != 1))
            player_menu_input(rec, p2, 0);
        if (U8(p1 + 0x969) == U32(g_local_player) || NET_MODE != 1) player_menu_input(rec, p1, 1);
    }
    backspace_key = backspace_goes_back((uint8_t)players_arg) ? KEY_ESCAPE : KEY_BACKSPACE;
    menu_input_poll(rec);
    backspace_key = KEY_BACKSPACE;
    net_end_frame();
    apply_cheat(rec, 0x153);
    if (players) har_read_inputs(U32(g_player1));
    if (players == 100) har_read_inputs(U32(g_player2));
    uint32_t click = mouse_key();
    if (click && !U32(rec + MI_NEXT)) U32(rec + MI_NEXT) = click;
    return U16(U32(g_controls) + 4);
}

/* Wait (up to 250 ticks) until no key or joystick button is held or a new key is typed; the BIOS
   key buffer is emptied before and after. */
void wait_key_release(gptr ctl) {
    ICOUNT(20);
    uint32_t start = ticks();
    bios_keys_drop();
    if (NET_MODE == 1) return;
    int done = 0;
    while (!done) {
        if (start + 250 <= ticks()) break;
        uint32_t now = ticks();
        done = 1;
        ICOUNT(1420);
        if (start > now) start = 0;
        for (int16_t sc = 0; sc < 255; sc++)
            if (KEY(sc)) done = 0;
        joystick_read(ctl);
        if (U8(ctl + CTL_JOY_A_ENABLED) && (U8(ctl + CTL_JOY_A + JOY_STATE) & 3)) done = 0;
        if (U8(ctl + CTL_JOY_B_ENABLED) && (U8(ctl + CTL_JOY_B + JOY_STATE) & 3)) done = 0;
        if (bios_keybrd(1)) done = 1;
        IRQ_POLL();
    }
    bios_keys_drop();
    U8(ctl + CTL_BUTTONS) &= 0xFC;
}

/* Is a key or a button of a joystick held? */
bool anything_held(void) {
    gptr ctl = U32(g_controls);
    bool held = false;
    for (int16_t sc = 0; sc < 255; sc++) held |= KEY(sc) != 0;
    joystick_read(ctl);
    held |= U8(ctl + CTL_JOY_A_ENABLED) && U8(ctl + CTL_JOY_A + JOY_STATE) & 3;
    held |= U8(ctl + CTL_JOY_B_ENABLED) && U8(ctl + CTL_JOY_B + JOY_STATE) & 3;
    return held;
}

/* Before a new screen: wait until the key or button that led there is let go, or it would choose something at once. The
   original has no need for this, as loading takes it long enough. So it doesn't wait for longer than that, and
   unlike wait_key_release it isn't ended by a held key that repeats. */
void wait_let_go(void) {
    enum { LOADING = 60 /* ticks */ };
    if (!loading_is_fast() || NET_MODE == 1) return;
    uint32_t start = ticks();
    for (;;) {
        if (!anything_held() || ticks() - start >= LOADING) return;
        delay_ticks(10);
    }
}

/* Copy the joystick calibration and game speed from the settings (speed capped at 10). */
void settings_apply(void) {
    ICOUNT(21);
    if (NET_MODE != 1) {
        gptr ctl = U32(g_controls);
        U32(ctl + CTL_JOY_A + JOY_CENTER) = U32(g_settings_joy_a);
        U32(ctl + CTL_JOY_A + 0x18) = U32(g_settings_joy_a + 4);
        U32(ctl + CTL_JOY_B + JOY_CENTER) = U32(g_settings_joy_b);
        U32(ctl + CTL_JOY_B + 0x18) = U32(g_settings_joy_b + 4);
    }
    U16(g_game_speed) = U16(g_settings_speed);
    if (I16(g_game_speed) > 10) U16(g_game_speed) = 10;
}

/* Create and install the keyboard handler object at owner + 0x0C. */
void keyboard_create(gptr owner) {
    ICOUNT(14);
    gptr kb = call_guest(w_operator_new, 1, 0, 0, 0);
    if (kb) kb = keyboard_install(kb);
    U32(owner + 0x0C) = kb;
    if (!kb) fatal_message(0xA7, 0x28F, 0x80DF8 /* "miscover.cpp" */);
}

/* Read the game port for joystick j (+0: 1 = A, 2 = B; any other value uses the axis mask
   the caller left in CX): its two buttons into bits 0..1 of +8, then wait for the axis
   timers; a timeout clears +0x20 (present) and counts in +0x22. */
void joystick_poll(gptr j) {
    ICOUNT(62);
    uint32_t mask = U8(j) == 1 ? 1 : U8(j) == 2 ? 4 : ECX;
    U8(j + 0x20) = 1;
    io_out8(0x201, 0xFF);
    uint32_t v = io_in8(0x201);
    U32(j + 8) = (U32(j + 8) & ~1u) | !(v & (uint32_t)(int16_t)(mask << 4));
    U32(j + 8) = (U32(j + 8) & ~2u) | (uint32_t)!(v & (uint32_t)(int16_t)(mask << 5)) << 1;
    uint32_t axes = (uint32_t)(int16_t)(mask * 3);
    for (uint32_t n = 0; v & axes; n++) {
        v = io_in8(0x201);
        ICOUNT(10);
        if (n > 15000) {
            U8(j + 0x20) = 0;
            U16(j + 0x22)++;
            break;
        }
    }
}

/* Construct the controls object (g_controls): both joysticks unread and centred (0xCA), the
   second one marked as joystick 2, then read once. */
gptr controls_init(gptr ctl) {
    ICOUNT(31);
    U32(ctl + CTL_JOY_A + JOY_CENTER) = 0;
    U32(ctl + CTL_JOY_A + 0x18) = 0;
    U8(ctl + CTL_JOY_A + JOY_FRESH) = 0;
    U32(ctl + CTL_JOY_B + JOY_CENTER) = 0;
    U32(ctl + CTL_JOY_B + 0x18) = 0;
    U8(ctl + CTL_JOY_B + JOY_FRESH) = 0;
    U16(ctl + MI_BUTTON1_KEY) = 0xCA;
    U16(ctl + MI_BUTTON2_KEY) = 0xCA;
    U8(ctl + 0x415) = 0;
    U32(ctl + 0x42C) = 0;
    U32(ctl + 0x428) = 0;
    U8(ctl + 0x414) = 0;
    U8(ctl + 0x430) = 0;
    U8(ctl + 0x13) = 1;
    U16(ctl + 0x41A) = U16(ctl + 0x416);
    U16(ctl + 0x41C) = U16(ctl + 0x418);
    U8(ctl + CTL_JOY_A) = 1;
    U8(ctl + CTL_JOY_B) = 2;
    joystick_poll(ctl + CTL_JOY_A);
    joystick_poll(ctl + CTL_JOY_B);
    return ctl;
}

/* Read the menu controls while a match is on, updating the given robots (either may be 0). A pilot
   already beaten by a negative amount (+0x108) is set back to 0. Returns the menu key. */
uint16_t menu_read_players(gptr har1, gptr har2) {
    ICOUNT(30);
    joystick_read(U32(g_controls));
    if (har1 && I16(U32(g_pilot1) + 0x108) < 0) U16(U32(g_pilot1) + 0x108) = 0;
    if (har2 && I16(U32(g_pilot2) + 0x108) < 0) U16(U32(g_pilot2) + 0x108) = 0;
    uint16_t key = menu_input_read(U32(g_controls), 100);
    if (har1) har_read_inputs(har1);
    if (har2) har_read_inputs(har2);
    return key;
}

/* One step of calibrating a joystick, in the box (x0, y0)-(x1, y1): keep the largest reading of
   each axis as its range, and show the direction in a grid of 3 x 3 fields. Returns 1 if the
   direction changed, 0 if not, and -1 when a button or key is pressed. */
int32_t joystick_calibrate(gptr joy, int32_t x0_arg, int32_t y0_arg, int32_t x1_arg, int32_t y1_arg) {
    ICOUNT(110);
    int32_t x0 = (int16_t)x0_arg, y0 = (int16_t)y0_arg;
    int32_t width = ((int16_t)x1_arg - x0) / 4, height = ((int16_t)y1_arg - y0) / 4;
    gptr m = stack_alloc(MENU_SIZE);
    menu_items_reset(m);
    U16(m) = 4;
    for (int32_t i = 0; i < 9; i++) {
        ICOUNT(52);
        int32_t x = x0 + i % 3 * width + width / 2, y = y0 + i / 3 * height + height / 2;
        menu_item_add(m, i + 1, (int16_t)x, (int16_t)y, (int16_t)(x + width - 2), (int16_t)(y + height - 2), 1,
                      0x80E05 /* a block */);
    }
    U16(m) = 5;
    menu_select(m, 5);
    joystick_read(U32(g_controls));
    delay_ticks(20);
    if (U32(joy + JOY_X) > U32(joy + JOY_CENTER)) U32(joy + JOY_CENTER) = U32(joy + JOY_X);
    if (U32(joy + JOY_Y) > U32(joy + JOY_CENTER + 4)) U32(joy + JOY_CENTER + 4) = U32(joy + JOY_Y);
    joystick_direction(joy);
    static const uint8_t field[16] = {5, 2, 3, 6, 9, 8, 7, 4, 1, 5, 5, 5, 5, 5, 5, 5};    /* clockwise from up */
    uint32_t direction = U8(joy + JOY_STATE) >> 4;
    menu_select(m, field[direction]);
    menu_draw(m);
    int32_t result = 0;
    if ((U8(joy + JOY_STATE) & 3) || bios_keybrd(1)) {
        result = -1;
    } else if ((uint32_t)(int32_t)I16(g_joy_direction) != direction) {
        palette_pulse(g_screen, 0);
        U16(g_joy_direction) = (uint16_t)direction;
        result = 1;
    }
    menu_items_free(m);
    stack_free(MENU_SIZE);
    return result;
}
