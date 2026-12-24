/* setup.cpp - the configuration screens: gameplay, sound, players' controls, keys and joysticks,
 * rewritten from the recompiled code. */
#include "glow.h"
#include "guest.h"

/* The menus of these screens share one place. */
#define MENU_X I16(g_menu_x)
#define MENU_Y I16(g_menu_y)
#define MENU_WIDTH I16(g_menu_width)
#define MENU_HEIGHT I16(g_menu_height)
#define DRAW_BACKGROUND 0x1E5F8             /* menu_background_draw, as a callback */

#define CTL_JOY_A_FOUND 0x458               /* byte of g_controls: a joystick is connected */
#define CTL_JOY_B_FOUND 0x488

/* ---- what is behind the menus, and the help bar below them ------------------------------------- */

/* Draw the main menu's screen: g_menu_background while no fight is on. */
void menu_screen_draw(void) {
    ICOUNT(28);
    U8(g_screen_busy) |= 1;
    uint32_t step = ticks_since_last_frame(g_screen, 10);
    U32(g_menu_time) += step;
    scene_draw(U32(g_menu_time), step);
    U8(g_screen_busy) &= 0xFE;
}

/* The VIDEO OPTIONS menu has an entry that the original never shows, for simpler menus. Here it sets how strongly things
   glow (glow.c). */
#define MSG_MENUS_HELP 0x184
#define GLOW_HELP "Lightning, shots, flames and explosions glow.  Turn this off for the original look."

/* The text of a message for the help bar. */
static gptr help_text(int16_t id) {
    gptr text = lang_string(id);
    if (FIXED && id == MSG_MENUS_HELP && strlen(gstr(text)) >= strlen(GLOW_HELP)) strcpy(gstr(text), GLOW_HELP);
    return text;
}

/* The box at the bottom, 36 pixels high, with message `id` centred in it. */
static void help_bar_text(int16_t id, bool upper) {
    gptr font = U32(g_font);
    ICOUNT(50);
    draw_bevel_box(10, 0x96, 0x136, 0xBA);
    screen_draw_grid(g_screen, 10, 0x96, 0x136, 0xBA, 8, 0xFC);
    int32_t height = (int16_t)text_wrapped_height(font, 0xA0, 0x9A, help_text(id), 0xFD, 0xFF, 50, 6, 6, 0);
    if (upper) scores_name_upper(help_text(id));
    text_draw_wrapped(font, 0xA4, (int16_t)(0x9A + (36 - height) / 2 - 3), lang_string(id) /* as help_text left it */, U8(g_help_color), 0xFF, 50, 6, 6, 0);
}

static void help_bar_present(void) { screen_copy_rect(g_screen, 10, 0x96, 0x137, 0xBB); }

/* Draw the help bar with the text for the menu entry chosen: message g_help_base + *g_help_choice,
   or the one shown already when g_help_base is 0. It is copied to the screen when it changes.
   With g_help_skip set nothing is drawn, once. */
void help_bar_draw(void) {
    ICOUNT(13);
    if (U8(g_help_skip)) {
        U8(g_help_skip) = 0;
        return;
    }
    ICOUNT(35);
    uint16_t base = U16(g_help_base);
    help_bar_text(base ? (int16_t)(base + U16(U32(g_help_choice))) : I16(g_help_shown), true);
    if (!base || (int32_t)U32(U32(g_help_choice)) + (int16_t)base == I16(g_help_shown)) return;
    ICOUNT(9);
    U16(g_help_shown) = (uint16_t)(U16(U32(g_help_choice)) + base);
    help_bar_present();
}

/* Draw what is behind a menu, and the help bar. */
void menu_background_draw(void) {
    ICOUNT(3);
    if (U32(g_menu_background)) call_guest_at(U32(g_menu_background), 0, 0, 0, 0);
    help_bar_draw();
}

/* Show message `id` in the help bar until a menu asks for another. */
void help_bar_show(int32_t id) {
    ICOUNT(19);
    U16(g_help_base) = 0;
    U8(g_help_skip) = 1;
    U32(g_help_choice) = 0;
    menu_background_draw();
    if ((uint16_t)id == U16(g_help_shown)) return;
    ICOUNT(24);
    U16(g_help_shown) = (uint16_t)id;
    help_bar_text((int16_t)id, false);
    help_bar_present();
}

/* From now on the help bar explains entry *choice of a menu, with the messages from `base` on. */
static void help_for_menu(gptr choice, uint16_t base) {
    U32(g_help_choice) = choice;
    U16(g_help_base) = base;
}

/* ---- menu entries that show a setting ---------------------------------------------------------- */

#define MENU_TEXT(i) (g_menu_strings + (uint32_t)(i) * MENU_TEXTS)

/* The entries that show a setting: only those can be changed with the mouse's wheel. */
static uint32_t setting_entries;

/* Entry `i`: message `format`, with message `value` or the number `value` put in. */
static void entry_message(int i, int32_t format, int32_t value) {
    ICOUNT(18);
    setting_entries |= 1u << i;
    gptr text = lang_string((int16_t)value);
    call_guest_cdecl(w_sprintf, 3, MENU_TEXT(i), lang_string(format), text);
}
static void entry_number(int i, int32_t format, int32_t value) {
    ICOUNT(12);
    setting_entries |= 1u << i;
    call_guest_cdecl(w_sprintf, 3, MENU_TEXT(i), lang_string(format), value);
}

enum { MSG_OFF = 0xE7, MSG_ON = 0xE8, MSG_LEVELS = 0x14D /* bars for 0..10 */ };

/* An entry that ends in 'a' can be chosen (see menu_popup): take the letter away. */
static void entry_disable(int i) {
    ICOUNT(10);
    gptr text = MENU_TEXT(i);
    U8(text + (uint32_t)strlen(gstr(text)) - 1) = 0;
}

/* The volumes: a bar for 1..10, or "OFF". Without a sound card effects are only on or off. */
static void entry_effects_volume(int i, int32_t format) {
    entry_message(i, format, MSG_LEVELS + U8(g_sfx_volume_setting));
    if (!U8(g_sound_ready)) entry_message(i, format, MSG_ON);
    if (!U8(g_sfx_volume_setting) || !(U8(g_options) & 2)) entry_message(i, format, MSG_OFF);
}
static void entry_music_volume(int i, int32_t format) {
    entry_message(i, format, MSG_LEVELS + U8(g_music_volume_setting));
    if (!U8(g_music_volume_setting) || !(U8(g_options) & 1)) entry_message(i, format, MSG_OFF);
}

/* "GLOW" in place of MENUS, which can't be chosen. */
static void entry_glow(int i) {
    enum { MSG_NONE = 0xF5 /* then low, medium and high */ };
    uint32_t level = glow_level();
    gptr value = lang_string((int32_t)(level == GLOW_OFF ? MSG_OFF : MSG_NONE + level));
    setting_entries |= 1u << i;
    strcpy(gstr(MENU_TEXT(i)), "GLOW ");
    gstrcat(MENU_TEXT(i), value);
    strcat(gstr(MENU_TEXT(i)), "a");
}

/* Run the menu made of g_menu_strings, with the choice in the variable `choice`. */
static int32_t setup_menu(gptr choice, gptr title) {
    ICOUNT(22);
    menu_mouse_settings = setting_entries;
    int16_t key = (int16_t)menu_popup(MENU_X, MENU_Y, MENU_X + MENU_WIDTH, MENU_Y + MENU_HEIGHT, 11, 0, choice, title, DRAW_BACKGROUND);
    menu_mouse_settings = setting_entries = 0;
    return key;
}

static bool changes(int32_t key) { return key == KEY_ENTER || key == KEY_LEFT || key == KEY_RIGHT; }

/* The sound of a menu; for a setting it comes from the side of the arrow key. */
static void menu_sound(int32_t key) {
    screen_play_menu_sound(U32(g_buttons), key == KEY_LEFT ? 0 : key == KEY_RIGHT ? 0x140 : 0xA0, 2);
}

/* Take a step of a setting between `min` and `max`: down with Left, up with Right and Enter. */
static bool setting_step(gptr setting, int32_t key, int32_t min, int32_t max, int32_t step) {
    int32_t value = I16(setting);
    ICOUNT(12);
    if (key == KEY_LEFT ? value <= min : value >= max) return false;
    U16(setting) = (uint16_t)(value + (key == KEY_LEFT ? -step : step));
    return true;
}
static bool volume_step(gptr setting, int32_t key) {
    int32_t value = U8(setting);
    ICOUNT(12);
    if (key == KEY_LEFT ? value <= 0 : value >= 10) return false;
    U8(setting) = (uint8_t)(value + (key == KEY_LEFT ? -1 : 1));
    return true;
}

static bool speed_step(int32_t key) {
    enum { FASTEST = 10 };
    ICOUNT(9);
    int16_t speed = (int16_t)(U16(g_game_speed) + (key == KEY_LEFT ? -1 : 1));
    bool possible = key == KEY_LEFT ? speed >= 0 : speed <= FASTEST;
    if (!possible) speed = key == KEY_LEFT ? 0 : FASTEST;
    U16(g_game_speed) = (uint16_t)speed;
    U32(g_settings_speed) = (uint32_t)(int32_t)speed;
    return possible;
}

/* ---- keys and joysticks ------------------------------------------------------------------------ */

/* The two players can't use the same input device: if they do, the first one's becomes 0, and the
   second one's 1 if it was 0. */
void inputs_make_different(void) {
    ICOUNT(9);
    if (U16(g_player1_input) != U16(g_player2_input)) return;
    U16(g_player1_input) = 0;
    if (U16(g_player2_input) == 0) U16(g_player2_input) = 1;
}

/* The menu of a keyboard layout (ten scan codes at `layout`), where each key can be chosen and
   pressed anew. */
void keys_menu(int32_t x0, int32_t y0, int32_t x1, int32_t y1, gptr layout) {
    enum { KEYS = 10, DONE = 10, KEY_NAMES = 0x27E, NAMED = 109 };
    ICOUNT(45);
    int32_t width = (int16_t)((x1 - x0) / 8 - 1);
    gptr choice = stack_alloc(4);
    U32(choice) = 0;
    menu_background_draw();
    screen_present_all();
    help_for_menu(choice, 0x16B);
    for (bool done = false; !done;) {
        ICOUNT(60);
        load_menu_strings(0x160, 11);
        for (int i = 0; i < KEYS; i++) {
            ICOUNT(27);
            gptr text = MENU_TEXT(i);
            uint32_t code = U8(layout + (uint32_t)i);
            str_pad(U32(g_font), text, width - 1);
            if (code < NAMED) {                          /* the key's name on the right */
                gptr name = lang_string((int32_t)(KEY_NAMES + code));
                uint32_t length = (uint32_t)strlen(gstr(lang_string((int32_t)(KEY_NAMES + code))));
                ICOUNT(28 + 5 * length);
                gstrcpy(text + (uint32_t)(width - 1) - length, name);
            }
            gstrcpy(text + (uint32_t)strlen(gstr(text)), 0x80F78 /* "a" */);
        }
        int32_t key = (int16_t)menu_popup(x0, y0, x1, y1, 11, 0, choice, lang_string(0x15F), DRAW_BACKGROUND);
        wait_key_release(U32(g_controls));
        if (key == KEY_ENTER && I32(choice) < KEYS) {
            for (bool pressed = false; !pressed;) {
                ICOUNT(4 + 255 * 5);
                for (uint32_t code = 0; code < 255; code++) {
                    if (!U8(g_key_down + code)) continue;
                    U8(layout + U32(choice)) = (uint8_t)code;
                    pressed = true;
                    wait_key_release(U32(g_controls));
                }
                IRQ_POLL();
            }
        } else if (key == KEY_ESCAPE || (key == KEY_ENTER && U32(choice) == DONE)) {
            done = true;
        }
    }
    menu_background_draw();
    help_for_menu(0, 0);                                 /* `choice` is about to go */
    stack_free(4);
}

/* Calibrate joystick 1 or 2: moving it all the way round sets its range, a button or key ends it. */
void joystick_menu(int32_t joystick) {
    ICOUNT(60);
    gptr ctl = U32(g_controls), box = stack_alloc(ITEM_SIZE);
    int32_t x1 = (int16_t)(MENU_X + MENU_WIDTH), y1 = (int16_t)(MENU_Y + MENU_HEIGHT);
    menu_item_init(box, MENU_X, MENU_Y, x1, y1, 2, lang_string(0xD7), 0);
    call_guest_at(U32(g_menu_background), 0, 0, 0, 0);
    help_bar_show(0xD8);
    bool second = (int16_t)joystick == 2;
    gptr joy = ctl + (second ? 0x468 : 0x438), range = joy + 0x14;
    gptr setting = second ? g_settings_joy_b : g_settings_joy_a;
    U32(range) = 0;
    U32(range + 4) = 0;
    int16_t result;
    do {
        ICOUNT(75);
        menu_background_draw();
        U8(box + ITEM_FLAGS) = (U8(box + ITEM_FLAGS) | 2) & 0xFE;
        menu_item_draw(box);
        result = (int16_t)joystick_calibrate(joy, MENU_X, (int16_t)(MENU_Y + 0x28), x1, (int16_t)(MENU_Y + MENU_HEIGHT - 2));
        U32(setting) = U32(range);
        U32(setting + 4) = U32(range + 4);
        if (!(U8(g_options_hi) & 0x10)) frame_present();
        anim_table_new_frame(U32(g_anim_table));
        menu_item_present(box);
        palette_pulse(g_screen, 0xFF);
    } while (result == 0 || result == 1);
    menu_item_destroy(box);
    stack_free(ITEM_SIZE);
}

/* Set up input device `device` after it was chosen: the custom keyboard of player 1 or 2 (1, 2) or a
   joystick (3, 4); the others need nothing. */
void input_device_setup(int32_t device) {
    ICOUNT(35);
    gptr ctl = U32(g_controls);
    uint8_t keep = U8(ctl + 0x13);
    U8(ctl + 0x13) = (uint8_t)device;
    help_for_menu(0, 0);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    while (U8(ctl + 0x432) & 3) {                        /* until the buttons are let go */
        ICOUNT(14);
        read_controls(ctl, (uint8_t)device);
        IRQ_POLL();
    }
    U8(ctl + 0x13) = keep;
    switch ((uint16_t)device) {
    case 1: case 2:
        call_guest_at(U32(g_menu_background), 0, 0, 0, 0);
        keys_menu(0x19, 5, 0x127, 0x91, (uint16_t)device == 1 ? g_layout_left : g_layout_right);
        break;
    case 3: joystick_menu(1); break;
    case 4: joystick_menu(2); break;
    }
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    wait_key_release(U32(g_controls));
    har_set_controller(U32(g_player1));
}

/* The menu entry of an input device, or `other` for one that has none. */
static int32_t device_entry(int32_t device, int32_t other) {
    switch (device) {
    case 8: return 0;                                    /* the right side of the keyboard */
    case 7: return 1;                                    /* the left side */
    case 1: case 2: return 2;                            /* a custom keyboard */
    case 3: return 3;                                    /* joysticks */
    case 4: return 4;
    }
    return other;
}

/* Let player 1 or 2 choose an input device, other than the other player's, and set it up. */
void input_menu(int32_t player_arg) {
    enum { LEAVE = 5 };
    ICOUNT(90);
    int32_t player = (int16_t)player_arg;
    gptr choice = stack_alloc(4), help_choice = U32(g_help_choice);
    uint16_t help_base = U16(g_help_base);
    U32(choice) = 0;
    help_for_menu(choice, 0x1B7);
    inputs_make_different();
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    gptr setting = player == 2 ? g_player2_input : g_player1_input;
    int32_t device = I16(setting);
    U32(choice) = (uint32_t)device_entry(device, 0);
    /* The entry of the other player's device; -1 = none, where the original uses a variable it never set. */
    int32_t taken = device_entry(I16(player == 2 ? g_player1_input : g_player2_input), -1);

    for (bool open = true; open;) {
        ICOUNT(80);
        if (I32(choice) < 0) U32(choice) = 0;
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(0x1B0), player);
        load_menu_strings(0x1B1, 6);
        settings_apply();
        int32_t key = setup_menu(choice, g_message_buffer);
        int32_t entry = I32(choice);
        if (entry == taken && entry != 2) {              /* the other player has it */
            ICOUNT(12);
            U32(choice) = (uint32_t)device;              /* not its entry, as in the original */
            text_box_show(lang_string(0x9B), 0x28, 0x2C, 0x118, 0x74);
            menu_background_draw();
            screen_present_all();
            continue;
        }
        if (entry == LEAVE && key == KEY_ENTER) break;
        switch (entry) {
        case 0: device = 8; break;
        case 1: device = 7; break;
        case 2: device = player == 1 ? 1 : 2; break;
        case 3: case 4:
            device = entry;
            if (U8(U32(g_controls) + (entry == 3 ? CTL_JOY_A_FOUND : CTL_JOY_B_FOUND)) || key != KEY_ENTER) break;
            ICOUNT(11);
            text_box_show(lang_string(0xA1), 0x28, 0x2C, 0x118, 0x74);
            menu_background_draw();
            screen_present_all();
            key = 0;
            break;
        }
        if (key == KEY_ENTER) {
            ICOUNT(10);
            if (player == 1 || player == 2) {
                U16(setting) = (uint16_t)device;
                input_device_setup(device);
                if (player == 2) U16(g_player2_input_kept) = U16(g_player2_input);
            }
            open = false;
        } else if (key == KEY_ESCAPE) {
            open = false;
        }
    }
    /* The original leaves the help bar pointing at `choice`, gone from the stack, and draws one frame
       with the wrong message ("ALUMINUM (EASY)"). */
    help_for_menu(help_choice, help_base);
    stack_free(4);
}

/* ---- the menus --------------------------------------------------------------------------------- */

/* A field of `bits` bits, from bit `shift` on, of the option word at `word`. */
static uint32_t option_get(gptr word, uint32_t shift, uint32_t bits) { return U16(word) >> shift & ((1u << bits) - 1); }
static void option_set(gptr word, uint32_t shift, uint32_t bits, uint32_t value) {
    uint32_t mask = ((1u << bits) - 1) << shift;
    ICOUNT(14);
    U16(word) = (uint16_t)((U16(word) & ~mask) | (value << shift & mask));
}
static void option_flip(gptr word, uint32_t shift) { option_set(word, shift, 1, option_get(word, shift, 1) ^ 1); }

/* Start or stop the screen's own animations, as option bit 7 says. */
static void animations_apply(void) { (U8(g_options) & 0x80 ? buttons_highlight : buttons_unhighlight)(U32(g_buttons)); }

#define SETTINGS_REDRAW U8(U32(g_anim_table) + 8)

/* The VIDEO OPTIONS menu. */
void video_menu(void) {
    enum { SHADOWS, ANIMATION, PALETTE_ANIM, SNOW_CHECKING, SCREEN_SHAKES, MENUS, RESET, LEAVE };
    const gptr choice = 0x91354;
    ICOUNT(27);
    help_for_menu(choice, 0x17F);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    int32_t key;
    do {
        ICOUNT(60);
        settings_apply();
        load_menu_strings(0x177, 8);
        entry_message(SHADOWS, 0x177, 0xF5 + (int32_t)option_get(g_options, 2, 2));
        entry_message(ANIMATION, 0x178, MSG_OFF + (int32_t)option_get(g_options, 7, 1));
        entry_message(PALETTE_ANIM, 0x179, MSG_OFF + (int32_t)option_get(g_options, 8, 1));
        entry_message(SNOW_CHECKING, 0x17A, MSG_OFF + (int32_t)option_get(g_options, 11, 1));
        entry_message(SCREEN_SHAKES, 0x17B, MSG_OFF + (int32_t)option_get(g_options, 6, 1));
        if (FIXED) entry_glow(MENUS);
        else entry_message(MENUS, 0x17C, 0xEE + (int32_t)option_get(g_options, 15, 1));
        key = setup_menu(choice, lang_string(0x176));
        uint32_t entry = U32(choice);
        bool changed = false;
        if (changes(key)) {
            ICOUNT(20);
            if (entry == SHADOWS) {                      /* Left stops at 0 and starts over from 3, the others go round */
                option_set(g_options, 2, 2, option_get(g_options, 2, 2) + (key == KEY_LEFT ? 3 : 1));
                SETTINGS_REDRAW = 1;
                changed = true;
            }
            if (entry == ANIMATION) option_flip(g_options, 7), changed = true;
            animations_apply();
            if (entry == PALETTE_ANIM) option_flip(g_options, 8), changed = true;
            if (entry == SNOW_CHECKING) option_flip(g_options, 11), changed = true;
            if (entry == SCREEN_SHAKES) option_flip(g_options, 6), changed = true;
            if (entry == MENUS && FIXED) glow_level_set(glow_level() + (key == KEY_LEFT ? GLOW_LEVELS - 1 : 1)), changed = true;
            else if (entry == MENUS) option_flip(g_options, 15), changed = true;
            if (entry == RESET) {
                ICOUNT(10);
                U16(g_options) = (U16(g_options) & 0xF633) | 0x01CC;
                if (FIXED) glow_level_set(GLOW_MEDIUM);
                SETTINGS_REDRAW = 1;
                animations_apply();
            }
        }
        if (key == KEY_ENTER && entry == LEAVE) break;
        bios_keys_drop();
        if (changed) menu_sound(key);
    } while (key != KEY_ESCAPE);
    ICOUNT(11);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
}

/* The end of the GAMEPLAY menu and of its advanced options. */
static void options_leave(void) {
    ICOUNT(28);
    help_for_menu(0, 0);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    anim_table_new_frame(U32(g_anim_table));
    menu_background_draw();
    help_bar_present();
    anim_table_new_frame(U32(g_anim_table));
    settings_apply();
}

/* The GAMEPLAY menu's advanced options. ENHANCE is for network games, which can't change the hit
   pause. */
void advanced_menu(void) {
    enum { REHIT, DEF_THROWS, THROW_RANGE, JUMP_HEIGHT, HIT_PAUSE, VITALITY, KNOCK_DOWN, BLOCK_DAMAGE, ENHANCE, LEAVE };
    const gptr choice = 0x91358;
    ICOUNT(29);
    help_for_menu(choice, 0x115);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    if (U8(g_cpu_level) > U8(g_cpu_level_limit)) U8(g_cpu_level_limit) = U8(g_cpu_level);
    int32_t key;
    do {
        ICOUNT(80);
        load_menu_strings(0x104, 10);
        settings_apply();
        entry_message(REHIT, 0x104, MSG_OFF + (int32_t)option_get(g_options_hi, 2, 1));
        entry_message(DEF_THROWS, 0x105, MSG_OFF + (int32_t)option_get(g_options_hi, 3, 1));
        entry_number(THROW_RANGE, 0x106, I16(g_throw_range));
        entry_number(JUMP_HEIGHT, 0x107, I16(g_jump_height));
        entry_number(HIT_PAUSE, 0x108, I16(g_hit_pause));
        entry_number(VITALITY, 0x109, I16(g_vitality));
        entry_message(KNOCK_DOWN, 0x10A, 0x111 + (int32_t)option_get(g_options_hi, 0, 2));
        entry_number(BLOCK_DAMAGE, 0x10B, I16(g_block_damage));
        entry_message(ENHANCE, 0x10C, 0x10E + (int32_t)option_get(g_options2, 3, 2));
        if (U8(g_net_mode) == 1) {
            entry_disable(HIT_PAUSE);
            gptr text = MENU_TEXT(ENHANCE);
            ICOUNT(15);
            gstrcpy(text + (uint32_t)strlen(gstr(text)), 0x80F7A /* "a" */);
        }
        U16(g_help_shown) = 0;
        key = setup_menu(choice, lang_string(0x11F));
        uint32_t entry = U32(choice);
        bool changed = false;
        if (changes(key)) {
            ICOUNT(45);
            switch (entry) {
            case REHIT: option_flip(g_options_hi, 2); break;
            case DEF_THROWS: option_flip(g_options_hi, 3); break;
            case THROW_RANGE: changed = setting_step(g_throw_range, key, 0, 300, 20); break;
            case JUMP_HEIGHT: changed = setting_step(g_jump_height, key, 80, 130, 5); break;
            case HIT_PAUSE: changed = setting_step(g_hit_pause, key, 0, 10, 1); break;
            case VITALITY: changed = setting_step(g_vitality, key, 80, 400, 20); break;
            case KNOCK_DOWN:
                option_set(g_options_hi, 0, 2, option_get(g_options_hi, 0, 2) + 1);
                changed = true;
                break;
            case BLOCK_DAMAGE: changed = setting_step(g_block_damage, key, 0, 35, 5); break;
            case ENHANCE: {
                uint32_t value = option_get(g_options2, 3, 2);
                ICOUNT(7);
                if (key == KEY_LEFT ? value == 0 : value >= 2) break;
                option_set(g_options2, 3, 2, value + (key == KEY_LEFT ? 3 : 1));
                changed = true;
                break;
            }
            }
            if (entry == LEAVE && key == KEY_ENTER) break;
        }
        bios_keys_drop();
        if (changed) menu_sound(key);
    } while (key != KEY_ESCAPE);
    options_leave();
}

/* Save the settings at the end of a configuration menu; whether drawings go directly to the screen
   (bit 4 of g_options_hi) follows option bit 15. */
static void setup_save(gptr name) {
    ICOUNT(24);
    settings_apply();
    option_set(g_options_hi, 4, 1, option_get(g_options, 15, 1));
    settings_save(name);
}

/* The configuration menu of a paused fight, drawn over what `background` (0 = nothing) draws. */
void fight_menu(uint32_t background) {
    enum { RETURN, EFFECTS, MUSIC, SPEED, VIDEO, HELP, QUIT, FORFEIT };
    const gptr choice = 0x91368;
    ICOUNT(24);
    uint16_t input2 = U16(g_player2_input);
    U16(g_help_shown) = 0;
    U8(g_fight_left) = 0;
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    U32(g_menu_background) = background;
    help_for_menu(choice, 0x13D);
    int32_t key;
    do {
        ICOUNT(60);
        load_menu_strings(0x135, 8);
        settings_apply();
        entry_message(SPEED, 0x138, MSG_LEVELS + U16(g_game_speed));
        bool versus = U8(g_match_kind) == 2;                  /* no tournament: quit, else forfeit */
        gstrcpy(MENU_TEXT(versus ? FORFEIT : QUIT), versus ? 0x80F86 : 0x80F88 /* " " */);
        entry_effects_volume(EFFECTS, 0x136);
        entry_music_volume(MUSIC, 0x137);
        key = setup_menu(choice, lang_string(0x134));
        uint32_t entry = U32(choice);
        ICOUNT(35);
        if (entry == RETURN && key == KEY_ENTER) break;
        if (entry == EFFECTS && changes(key) && U8(g_options) & 2) {
            volume_step(g_sfx_volume_setting, key);
            if (!U8(g_sound_ready)) U8(g_sfx_volume_setting) = key == KEY_LEFT ? 0 : 10;
            sound_apply_volumes();
        }
        if (entry == MUSIC && changes(key) && U8(g_options) & 1) {
            volume_step(g_music_volume_setting, key);
            sound_apply_volumes();
        }
        if (entry == SPEED && changes(key)) speed_step(key);
        if (entry == VIDEO && changes(key)) {
            video_menu();
            help_for_menu(choice, 0x13D);
        }
        if (entry == HELP && key == KEY_ENTER) {
            ICOUNT(13);
            fight_frame_show();
            help_show(0x1E5C8 /* fight_frame_draw */, 9);
            help_for_menu(choice, 0x13D);
            menu_background_draw();
            screen_present_all();
            if (U8(g_options_hi) & 0x10) help_bar_draw();
        }
        if ((entry == QUIT || entry == FORFEIT) && key == KEY_ENTER) {
            U8(g_fight_left) = 1;
            break;
        }
        bios_keys_drop();
    } while (key != KEY_ESCAPE);

    ICOUNT(40);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    anim_table_new_frame(U32(g_anim_table));
    if (background) call_guest_at(background, 0, 0, 0, 0);
    screen_present_all();
    frame_present();
    anim_table_new_frame(U32(g_anim_table));
    if (input2 != U16(g_player2_input) && ((int16_t)input2 == 5 || I16(g_player2_input) == 5)) {
        U32(g_melee_chosen) = 0;
        melee_reset();
    }
    setup_save(0x80F8A /* "setup.cfg" */);
}

/* Play sound effect `number` until it ends, if it repeats at most until a key is pressed. */
static void sound_test(uint32_t number) {
    ICOUNT(40);
    gptr entry = g_sound_table + number * 0x14;
    sound_load(number);
    int32_t voice = (int16_t)sound_play(entry, 0x41, 0, 10, 0);
    do {
        ICOUNT(18);
        IRQ_POLL();
        if (!voice_is_playing((uint32_t)voice) || voice == -1 || !(U8(entry + 0x12) & 2)) break;
    } while (!bios_keybrd(1));
    bios_keys_drop();
    sample_release(entry);
}

/* The configuration menu of the main menu, drawn over what `background` (0 = nothing) draws. */
void config_menu(uint32_t background) {
    enum { PLAYER_1, PLAYER_2, VIDEO, EFFECTS, MUSIC, SOUND_TEST, STEREO, LEAVE };
    enum { SOUNDS = 300 };
    const gptr choice = 0x91360;
    ICOUNT(19);
    U16(g_help_shown) = 0;
    U32(g_menu_background) = background;
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    help_for_menu(choice, 0x1A8);
    int32_t key;
    do {
        ICOUNT(70);
        load_menu_strings(0x19E, 8);
        settings_apply();
        if (U8(g_cheat_847bd)) entry_number(SOUND_TEST, 0x1A3, I32(g_sound_test));
        else entry_disable(SOUND_TEST);
        entry_effects_volume(EFFECTS, 0x1A1);
        entry_music_volume(MUSIC, 0x1A2);
        entry_message(STEREO, 0x1A4, 0x1A6 + (int32_t)option_get(g_options2, 0, 1));
        if (U8(g_net_mode) == 1) U8(MENU_TEXT(PLAYER_2) + 1) = 0;
        if (U8(g_options) & 1) sound_apply_volumes();
        key = setup_menu(choice, lang_string(0x19D));
        uint32_t entry = U32(choice);
        bool changed = false;
        ICOUNT(40);
        if (entry == LEAVE && key == KEY_ENTER) break;
        if (changes(key)) switch (entry) {
        case PLAYER_1: case PLAYER_2:
            input_menu(entry == PLAYER_1 ? 1 : 2);
            menu_background_draw();
            screen_present_all();
            help_for_menu(choice, 0x1A8);
            break;
        case VIDEO:
            video_menu();
            help_for_menu(choice, 0x1A8);
            break;
        case EFFECTS:
            if (!(U8(g_options) & 2)) break;
            if (!U8(g_sound_ready)) {
                U8(g_sfx_volume_setting) = U8(g_sfx_volume_setting) ? 0 : 10;
                changed = true;
            } else {
                changed = volume_step(g_sfx_volume_setting, key);
            }
            sound_apply_volumes();
            break;
        case MUSIC:
            if (!(U8(g_options) & 1)) break;
            changed = volume_step(g_music_volume_setting, key);
            sound_apply_volumes();
            break;
        case SOUND_TEST: {
            if (!(U8(g_options) & 2)) break;
            ICOUNT(10);
            int32_t step = U8(g_key_down + 33 /* F */) ? 10 : 1;
            if (key == KEY_LEFT) {
                U32(g_sound_test) -= (uint32_t)step;
                if (I32(g_sound_test) < 1) U32(g_sound_test) = SOUNDS - 1;
            } else if (key == KEY_RIGHT) {
                U32(g_sound_test) += (uint32_t)step;
                if (I32(g_sound_test) >= SOUNDS) U32(g_sound_test) = 1;
            } else {
                sound_test(U32(g_sound_test));
            }
            changed = key != KEY_ENTER;
            sound_apply_volumes();
            break;
        }
        case STEREO:
            option_flip(g_options2, 0);
            changed = true;
            break;
        }
        if (changed) menu_sound(key);
        bios_keys_drop();
    } while (key != KEY_ESCAPE);

    ICOUNT(10);
    anim_table_new_frame(U32(g_anim_table));
    if (background) call_guest_at(background, 0, 0, 0, 0);
    else screen_present_all();
    anim_table_new_frame(U32(g_anim_table));
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    setup_save(0x80F7C /* "setup.cfg" */);
}

/* An option of `bits` bits that Left lowers and the other keys raise, from 0 to `highest`. False: it was at the end. */
static bool option_step(gptr word, uint32_t shift, uint32_t bits, int32_t key, uint32_t highest) {
    uint32_t value = option_get(word, shift, bits);
    ICOUNT(7);
    if (key == KEY_LEFT ? !value : value >= highest) return false;
    option_set(word, shift, bits, key == KEY_LEFT ? value - 1 : value + 1);
    return true;
}

/* Take the last letter of an entry away as well, with the 'a' for "can be chosen". */
static void entry_cut(int i) {
    ICOUNT(9);
    gptr text = MENU_TEXT(i);
    U8(text + (uint32_t)strlen(gstr(text)) - 2) = 0;
}

/* The GAMEPLAY menu. Trying to raise the computer's level again and again allows the last but one of them. */
void gameplay_menu(void) {
    enum { SPEED, FIGHT_MODE, POWER_1, POWER_2, HAZARDS, CPU, ROUNDS, ADVANCED, CONFIGURATION, LEAVE };
    enum { TRIES = 20, DEADLY = 5, POWERS = 7, MOST_ROUNDS = 3 };
    const gptr choice = 0x9135C;
    int16_t tries = 0;
    ICOUNT(20);
    help_for_menu(choice, 0x12A);
    screen_play_menu_sound(U32(g_buttons), 0xA0, 2);
    if (U8(g_cpu_level) > U8(g_cpu_level_limit)) U8(g_cpu_level_limit) = U8(g_cpu_level);
    int32_t key;
    do {
        ICOUNT(60);
        load_menu_strings(0x120, 10);
        settings_apply();
        entry_message(SPEED, 0x120, MSG_LEVELS + U16(g_game_speed));
        entry_message(FIGHT_MODE, 0x121, 0xDC + (int32_t)option_get(g_options, 5, 1));
        entry_message(POWER_1, 0x122, 0x145 + (int32_t)option_get(g_options_hi, 5, 5));
        entry_message(POWER_2, 0x123, 0x145 + (int32_t)option_get(g_options_hi, 10, 5));
        entry_message(HAZARDS, 0x124, MSG_OFF + (int32_t)option_get(g_options, 4, 1));
        entry_message(CPU, 0x125, 0x158 + U8(g_cpu_level));
        if (U8(g_net_mode) == 1) {
            entry_cut(CPU);
            entry_cut(SPEED);
        } else {
            entry_cut(CONFIGURATION);
        }
        int32_t rounds = (int32_t)option_get(g_options2, 1, 2);
        setting_entries |= 1u << ROUNDS;
        call_guest_cdecl(w_sprintf, 4, MENU_TEXT(ROUNDS), lang_string(0x126), rounds + 1, 2 * rounds + 1);
        if (!rounds) call_guest_cdecl(w_sprintf, 2, MENU_TEXT(ROUNDS), lang_string(0xEB));
        if (!U8(g_advanced_mode)) entry_cut(ADVANCED);

        U16(g_help_shown) = 0;
        key = setup_menu(choice, lang_string(0x11F));
        uint32_t entry = U32(choice);
        bool changed = false;
        ICOUNT(30);
        if (entry == LEAVE && key == KEY_ENTER) break;
        if (changes(key)) switch (entry) {
        case SPEED:
            changed = speed_step(key);
            break;
        case FIGHT_MODE:
            if (U8(g_melee_extra)) {
                option_flip(g_options, 5);
                changed = true;
                break;
            }
            ICOUNT(16);
            option_set(g_options, 5, 1, 0);
            text_box_show(lang_string(0xF0) /* only in the full version */, 0x28, 0x2C, 0x118, 0x74);
            menu_background_draw();
            screen_present_all();
            break;
        case POWER_1: changed = option_step(g_options_hi, 5, 5, key, POWERS); break;
        case POWER_2: changed = option_step(g_options_hi, 10, 5, key, POWERS); break;
        case HAZARDS:
            option_flip(g_options, 4);
            changed = true;
            break;
        case CPU:
            ICOUNT(15);
            if (key == KEY_LEFT) {
                if (U8(g_cpu_level)) U8(g_cpu_level)--, changed = true;
                break;
            }
            if (U8(g_cpu_level) < U8(g_cpu_level_limit)) U8(g_cpu_level)++, changed = true;
            if (++tries > TRIES) U8(g_cpu_level_limit) = DEADLY;
            break;
        case ROUNDS:                                         /* goes round */
            if (!option_step(g_options2, 1, 2, key, MOST_ROUNDS)) option_set(g_options2, 1, 2, key == KEY_LEFT ? MOST_ROUNDS : 0);
            changed = true;
            break;
        case ADVANCED:
            if (key == KEY_LEFT) break;
            advanced_menu();
            help_for_menu(choice, 0x12A);
            break;
        case CONFIGURATION:                                  /* only in a network game: the others wait for who opens it */
            if (key == KEY_LEFT) break;
            ICOUNT(15);
            if (U8(U32(g_controls) + 8) == U32(g_local_player)) {
                U8(g_net_wait_reply) = 1;
                config_menu(U32(g_menu_background));
                net_wait_reply();
            } else {
                net_wait_ready();
            }
            net_flush_frames();
            help_for_menu(choice, 0x12A);
            break;
        }
        if (entry != CPU) tries = 0;
        bios_keys_drop();
        if (changed) menu_sound(key);
    } while (key != KEY_ESCAPE);
    options_leave();
}

/* ---- at the start ------------------------------------------------------------------------------- */

/* At the start of the game: a player whose joystick isn't there gets the keyboard, with a message,
   and the two players get different inputs. */
void inputs_check(void) {
    ICOUNT(75);
    int32_t player = 0, joystick = 0;
    U32(0x87274) = 0x69000;
    backdrop_replace(0x76A, 0x80F94 /* "setup.cpp" */);
    backdrop_load(0x80F9E /* "main.bk" */);
    frame_restore(U32(g_buttons));
    palette_set_level(g_screen, 0);
    screen_present_all();
    U32(g_menu_background) = 0x1E5F0 /* menu_screen_draw */;
    sound_card_is_none_or_ultrasound();
    for (int32_t p = 1; p <= 2; p++) {
        gptr setting = p == 1 ? g_player1_input : g_player2_input;
        for (int32_t j = 1; j <= 2; j++) {
            if (I16(setting) != 2 + j || U8(U32(g_controls) + (j == 1 ? CTL_JOY_A_FOUND : CTL_JOY_B_FOUND))) continue;
            U16(setting) = 8;
            player = p;
            joystick = j;
        }
    }
    if (player) {
        ICOUNT(23);
        frame_restore(U32(g_buttons));
        screen_present_all();
        palette_set_all(g_screen, g_robot_palette);
        call_guest_cdecl(w_sprintf, 4, g_message_buffer, lang_string(0x9A), joystick, player);
        text_box_show(g_message_buffer, 0x28, 0x3C, 0x118, 0x74);
    }
    inputs_make_different();
    memset(mem + U32(g_back_buffer), 0, FRAME_SIZE);
}
