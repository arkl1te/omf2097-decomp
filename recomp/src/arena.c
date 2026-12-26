/* Arena objects and the robots fighting in it, rewritten from the recompiled code.
 *
 * The arena holds 200 objects of 0x44 bytes starting at +0x63FC. */
#include <stdlib.h>

#include "dents.h"
#include "fields.h"
#include "flames.h"
#include "har.h"
#include "heat.h"
#include "icepit.h"
#include "newsphoto.h"
#include "portraits.h"
#include "particles.h"
#include "poses.h"
#include "sand.h"
#include "shine.h"
#include "spikes.h"
#include "tags.h"

static uint32_t object_kind(gptr o) { return (uint16_t)(U16(o + OBJ_KIND) << 2) >> 8; }

/* Deactivate every arena object. */
void arena_objects_disable_all(gptr arena) {
    ICOUNT(1612);
    for (int16_t i = 0; i < ARENA_OBJECTS; i++) U8(ARENA_OBJECT(arena, i) + OBJ_FLAGS) &= 0xFE;
}

/* Is there an object of kind `kind` (non-zero) or belonging to `owner` (non-zero)? */
uint32_t arena_object_exists(gptr arena, uint32_t kind_arg, uint32_t owner) {
    ICOUNT(12);
    uint32_t kind = (uint8_t)kind_arg;
    for (int16_t i = 0; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT(arena, i);
        ICOUNT(owner ? 18 : 14);
        if ((kind == object_kind(o) && kind) || (owner && owner == U32(o + OBJ_OWNER))) return 1;
    }
    return 0;
}

/* Choose who controls a robot: its player's input setting, or 9 (the network) for the remote
   side of a network game. Bit 0x40 of +0x943 marks the second player. */
void har_set_controller(gptr har) {
    ICOUNT(16);
    int second = U8(har + 0x943) & 0x40;
    U8(har + 0x34) = 0;
    U8(har + 0x4E) = second ? U8(g_player2_input) : U8(g_player1_input);
    if (U8(g_net_mode) != 1) return;
    int remote = second ? U8(g_net_host) != 0 : U8(g_net_host) == 0;
    U8(har + 0x968) = !second;
    U8(har + HAR_PLAYER) = second != 0;
    U8(har + 0x4E) = remote ? 9 : U8(g_player1_input);
}

/* Is (x, y), relative to the robot's position, inside its current animation frame's sprite? */
uint32_t har_hit_test(gptr har, int32_t x, int32_t y) {
    ICOUNT(19);
    gptr sprite = har + 0x0C + (uint32_t)(U16(har + 0x1DC) & 0x1F) * 16;
    return sprite_hit_test(sprite, (int16_t)x + I16(har + 4), (int16_t)y + I16(har + 6));
}

/* a scaled by 64 / (64 + f) for positive f, otherwise by (64 - f) / 64. */
int32_t scale_by_factor(int32_t a, int32_t f) {
    ICOUNT(12);
    if (f > 0) return (a << 6) / (f + 64);
    return (a * 64 - a * f) >> 6;
}

/* Clear flag 0x10 of moves 15..69 of a robot's animation file (0x230 bytes per move). */
void af_moves_clear_flag10(gptr af) {
    ICOUNT(452);
    for (int16_t i = 15; i < 70; i++) U8(af + 0xB90 + (uint32_t)i * 0x230) &= 0xEF;
}

/* Distance (whole pixels) from an object to its target (+0xF8), positions in 24.8 fixed point. */
uint32_t object_target_distance(gptr o) {
    ICOUNT(58);
    gptr t = U32(o + 0xF8);
    int32_t dx = I32(t + 0xA8) - I32(o + 0xA8), dy = I32(t + 0xAC) - I32(o + 0xAC);
    dx = (dx < 0 ? -dx : dx) >> 8;
    dy = (dy < 0 ? -dy : dy) >> 8;
    int32_t d2 = dx * dx + dy * dy;
    if (d2 <= 0) return 0;
    return (uint32_t)((int32_t)fixed_sqrt(d2 << 8) >> 8);
}

/* A mirrored robot (flag 2 of +0x940) swaps the direction in the high nibble of *state:
   back/forward pairs 2<->8, 4<->6, 3<->7. */
void har_mirror_direction(gptr har, gptr state) {
    static const uint8_t swap[16] = {[2] = 8, [4] = 6, [3] = 7, [8] = 2, [6] = 4, [7] = 3};
    ICOUNT(7);
    if (!(U8(har + 0x940) & 2)) return;
    ICOUNT(15);
    uint32_t dir = (U32(state) & 0xF0) >> 4;
    if (swap[dir]) U8(state) = (U8(state) & 0x0F) | (uint8_t)(swap[dir] << 4);
}

/* Does the robot's recent input (the string at +0x1F9) match the move's key sequence? Keys
   compare as unsigned input byte against signed pattern byte, as in the original. With option
   bit 8 of g_options_hi, a computer-controlled robot (+0x1F1 == 2) whose input starts with '6'
   also accepts '6' where the pattern says '4', as long as the sequence is under 100 keys. */
uint32_t har_input_matches(gptr har, gptr pattern) {
    ICOUNT(24);
    gptr input = har + 0x1F9;
    int16_t len = (int16_t)strlen(gstr(input));
    if ((U8(g_options_hi) & 8) && U8(har + 0x1F1) == 2 && U8(har + 0x1FA) == '6') {
        int16_t i = 0;
        ICOUNT(14);
        for (; i < len; i++) {
            ICOUNT(13);
            if (U8(pattern + i) == '4' && U8(input + i) == '6') continue;
            if ((uint32_t)U8(input + i) != (uint32_t)(int32_t)I8(pattern + i)) i = 100;
        }
        if (i < 100) return 1;
    }
    for (int16_t i = 0; i < len; i++) {
        ICOUNT(9);
        if ((uint32_t)U8(input + i) != (uint32_t)(int32_t)I8(pattern + i)) return 0;
    }
    return 1;
}

/* Animation strings (at +0x19C) are letters (the sprite) each followed by a duration in
   ticks. Find the last position whose total duration stays within `time`: returns its
   offset in the string and stores the total at *total_out. */
int32_t anim_string_seek(gptr o, int32_t time, gptr total_out) {
    ICOUNT(5);
    gptr start = U32(o + 0x19C), p = start;
    int16_t len = (int16_t)strlen(gstr(start)), total = 0;
    int32_t result = 0;
    ICOUNT(28 + len);
    while ((int32_t)(p - start) < len) {
        ICOUNT(29);
        while (!(I8(p) >= 'A' && I8(p) <= 'Z')) p++;
        p++;
        uint16_t n = (uint16_t)(I8(p) - '0');
        p++;
        if (I8(p) >= '0')
            while (I8(p) <= '9') {
                ICOUNT(13);
                n = (uint16_t)(n * 10 + (I8(p) - '0'));
                int8_t next = I8(p + 1);
                p++;
                if (next < '0') break;
            }
        total = (int16_t)(total + n);
        p++;
        if (total > (int16_t)time) break;
        result = (int32_t)(p - start);
        U16(total_out) = (uint16_t)total;
    }
    return result;
}

/* Checksum of an animation: its records, the ten strings at +0x1A0, the string at +0x19C
   and the first 11 header bytes. */
uint32_t anim_checksum(gptr a) {
    ICOUNT(105 + 9 * U8(a + 0x0A));
    uint32_t sum = 0;
    for (int32_t i = 0; i < U8(a + 0x0A); i++) sum ^= record_checksum(a + 0x0C + 16 * (uint32_t)i);
    for (uint32_t k = 0; k < 10; k++) {
        gptr s = U32(a + 0x1A0 + 4 * k);
        if (s) {
            int32_t len = (int32_t)strlen(gstr(s));
            ICOUNT(13 + len);
            sum ^= data_checksum(s, len);
        }
    }
    gptr s = U32(a + 0x19C);
    if (s) {
        int32_t len = (int32_t)strlen(gstr(s));
        ICOUNT(12 + len);
        sum ^= data_checksum(s, len);
    }
    return data_checksum(a, 11) ^ sum;
}

/* Advance a screen's animations by `step` ticks (0 when over 50): buttons that are always on
   (+0x376 == 0xFF) or randomly triggered (one in +0x37A per tick) run from frame 0 to their
   start frame; active arena objects' timers (+0x6438) advance by step - 1. */
void screen_animate(gptr screen, uint32_t unused, uint32_t step_arg) {
    (void)unused;
    uint16_t step = (uint16_t)step_arg > 50 ? 0 : (uint16_t)step_arg;
    U8(g_screen_busy) |= 1;
    ICOUNT(24 + 7 * 50 + 8 * 200);
    screen_music_start();
    for (int16_t i = 0; i < 50; i++) {
        gptr b = screen + (uint32_t)i * 0x1F8;
        if (!(U8(b + 0x368) & 0x40)) continue;
        ICOUNT(25);
        if (U8(b + 0x376) == 0xFF) U8(b + 0x380) |= 1;
        if (!(U8(b + 0x380) & 1) && U16(b + 0x37A)) {
            uint32_t chance = random_below(U16(b + 0x37A));
            if (lasting_chances) chance = lasting_below(U16(b + 0x37A));
            if ((int32_t)chance < (int32_t)step) {
                U16(b + 0x374) = 0;
                U8(b + 0x380) |= 1;
            }
        }
        if (!(U8(b + 0x380) & 1)) continue;
        U16(b + 0x374) += step;
        if ((int16_t)U16(b + 0x374) > (int16_t)U16(b + 0x354)) U8(b + 0x380) &= 0xFE;
    }
    step--;
    for (int16_t i = 0; i < 200; i++) {
        gptr o = screen + (uint32_t)i * 0x44;
        if (U8(o + 0x6426) & 1) U16(o + 0x6438) += step, ICOUNT(2);
    }
    U8(g_screen_busy) &= 0xFE;
}

/* Play sound `index` of a screen at horizontal position x (0..320, panned around the centre;
   x == 0 keeps the pan in SI on entry, as the original does). Indexes 0..99 come from the
   screen's sound list (+0x16C), 100..199 and 200..299 from player 1's and player 2's robot.
   With sound effects off nothing plays; without a sound card the sound is shown as text.
   While animation tags have set g_sound_override, its pan and volume target replace these.
   Returns the voice, or -1. */
static int32_t play_sound(gptr screen, int16_t index, int32_t x, int32_t pan_without_x, uint32_t volume, int32_t priority,
                          int32_t pitch) {
    if (!index || !(U8(g_options) & 2)) return -1;
    int32_t pan = x ? (x - 0xA0) * 200 / 260 : pan_without_x, volume_target = 0;
    if (!priority) priority = 10;
    if (U16(g_sound_override)) {
        pan = I8(g_sound_override);
        volume_target = I8(g_sound_override + 2);
    }
    int32_t voice = -1;
    if (!U8(g_sound_ready)) {
        text_sound_schedule(U8(screen + SCREEN_SOUNDS + index));
    } else {
        int32_t id = -1;
        if (index < 100) id = U8(screen + SCREEN_SOUNDS + index);
        else if (index < 200) id = U8(U32(g_player1) + index - 0x54);
        else if (index < 300) id = U8(U32(g_player2) + index - 0xB8);
        if (id >= 0) {
            voice = sound_play(g_sound_table + (uint32_t)id * 0x14, (int32_t)volume, pan, priority, pitch);
        }
    }
    if (volume_target) voice_set_volume_target(voice, (uint32_t)volume_target);
    return voice;
}

int32_t screen_play_sound(gptr screen, int32_t index, int32_t x, uint32_t volume, int32_t priority, int32_t pitch) {
    return play_sound(screen, (int16_t)index, x, (int32_t)ESI, volume, priority, pitch);
}

/* Play a menu sound: screen_play_sound at x + 1 with volume 60, priority 10. */
int32_t screen_play_menu_sound(gptr screen, int32_t x, int32_t index) {
    ICOUNT(12);
    return screen_play_sound(screen, (int16_t)index, (int16_t)x + 1, 60, 10, 0);
}

static int32_t pan_of(int32_t x) { return (x - 0xA0) * 200 / 260; }

/* Play sound `index` of a robot (`har`) at x (0: at the robot's position, +0xA8 in 24.8 fixed
   point). Indexes 1..49 come from the robot's sound list (+0x10) - or, once, from the screen's
   when flag 8 of +0x933 is set - and 50 and up from the screen (screen_play_sound, index - 50).
   With the script's tag "t" set, an opponent that is neither networked (9), nor in move state +0x6C,
   nor controlled by input 5 or 6 silences the robot. Priority 0 means 10; indexes 1..3 always
   get 13. Sounds at the robot's position, and all with tag bit 0x200 in g_sound_tags, follow
   the robot's side in stereo. When the robot is networked (9) and its pilot's +0x108 is
   negative, the sound fades out (except index 4, or while the opponent's current move is of
   type 12 or 13). Returns the voice, or -1. */
int32_t har_play_sound(gptr har, int32_t index_arg, int32_t x, uint32_t volume, int32_t priority, int32_t pitch) {
    int16_t index = (int16_t)index_arg;
    uint32_t id = U8(har + 0x10 + index);
    int32_t voice = -1;
    U8(har + 0x52) = 0;
    ICOUNT(38);
    if (!index) return -1;
    if (U8(har + 0x933) & 8) {
        U8(har + 0x933) &= 0xF7;
        id = U8(U32(g_buttons) + SCREEN_SOUNDS + index);
    }
    if (!id) return -1;
    ICOUNT(68);
    if (U16(TAG_SOUND_IF_HIT)) {
        gptr opponent = U32(har + 0xF8);
        uint8_t input = U8(opponent + 0x4C);
        if (input != 9 && !U32(opponent + 0x6C) && input != 5 && input != 6) return -1;
    }
    if (!priority) priority = 10;
    if (index >= 1 && index <= 3) priority = 13;
    int32_t pan = U16(g_sound_override) ? U8(g_sound_override) : pan_of(x ? x : I32(har + 0xA8) >> 8);
    uint32_t second = (U16(har + 0x942) >> 14) & 1;
    if (index >= 50) {
        ICOUNT(13);
        voice = play_sound(U32(g_buttons), (int16_t)(index - 50), x, (int32_t)har, volume, priority, pitch);
    } else if (U8(g_sound_ready)) {
        ICOUNT(30);
        U16(har + 0x50) = U16(g_timer_ticks);
        voice = sound_play(g_sound_table + id * 0x14, (int32_t)volume, pan, priority, pitch);
        if ((!x && index < 10) || (U16(g_sound_tags) & 0x200)) voice_set_pan_source(voice, second);
    } else {
        text_sound_schedule((int32_t)id);
    }
    if (I16(U32(g_pilot1 + 4 * second) + 0x108) < 0 && U8(har + 0x4C) == 9 && index != 4) {
        gptr opponent = U32(har + 0xF8);
        ICOUNT(20);
        uint8_t type = U8(opponent + (uint32_t)U8(opponent + 0x4C) * 0x230 + 0xB61);
        if (type != 12 && type != 13) voice_set_fade(voice, 0x23, 0x37);
    }
    return voice;
}

/* Checksum of a robot move (0x230 bytes): its animation and the 0x2A bytes at +0x1E4. */
uint32_t move_checksum(gptr move) {
    ICOUNT(13);
    uint32_t data = data_checksum(move + 0x1E4, 0x2A);
    return anim_checksum(move) ^ data;
}

/* Checksum of a screen: the animations of its 50 buttons (0x1F8 bytes each, animation at
   +0x18C) that have flag 0x40 at +0x368. */
uint32_t screen_checksum(gptr screen) {
    ICOUNT(365);
    uint32_t sum = 0;
    for (int32_t i = 0; i < 50; i++) {
        gptr b = screen + (uint32_t)i * 0x1F8;
        if (U8(b + 0x368) & 0x40) sum ^= anim_checksum(b + 0x18C);
    }
    return sum;
}

/* The other player's nearest active arena object (index 1..199, owned by owner code
   2 - player in the low bits of +0x6424, with an animation that is showing) within 1000 pixels
   of `player`'s robot (using the low 16 bits of its x). As in the original, after the first
   hit only objects at distance 0 replace it. Returns the index, or 0. */
int32_t arena_find_near_object(gptr arena, uint32_t player_arg) {
    uint16_t player = (uint16_t)player_arg;
    int32_t x = I16(U32(g_player1 + 4 * (uint32_t)(int16_t)player) + 0xA8);
    int16_t owner = (int16_t)((player ^ 1) + 1), best = 1000;
    int32_t found = 0;
    ICOUNT(33);
    for (int16_t i = 1; i < 200; i++) {
        gptr o = ARENA_OBJECT(arena, i);
        ICOUNT(14);
        if ((U8(o + 0x6424) & 3) != owner || (object_cost(arena, o + OBJECT_BASE, 2), !(U8(o + OBJ_FLAGS) & 1))) continue;
        gptr e = U32(o + OBJ_OWNER);
        bool particle = object_is_particle(arena, o + OBJECT_BASE);
        if (particle) cost_free_begin();
        ICOUNT(3);
        bool harmless = !e || (ICOUNT(3), !U8(e + 0x1F5) && (ICOUNT(2), !U8(e + 0x1F4)));
        if (particle) cost_free_end();
        if (harmless) continue;
        int32_t d = (x - (int32_t)U32(o + 0x63FC)) >> 8;
        if (d < 0) d = -d;
        ICOUNT(15);
        if (d >= best) continue;
        ICOUNT(13);
        found = i;
        best = 1;
    }
    return found;
}

/* ---- set-up and clean-up of screens and arenas ----------------------------------------------- */

#define TYPE_BUTTON 0x296D0u    /* C++ array element description */

/* Construct a screen: 50 buttons, 200 objects and a saved background. */
gptr backdrop_init(gptr o) {
    ICOUNT(6000);
    o = call_guest(w_array_construct, o + 0x18C, 50, TYPE_BUTTON, 0) - 0x18C;
    U8(o + 0x0D) = 0xFF;
    U8(o + 0x120) &= 0x84;
    U8(g_replay_flags) &= 0xF7;
    U32(g_music_wanted) = 0;
    memset(mem + ARENA_OBJECT(o, 0) + 0x63FC, 0, ARENA_OBJECTS * 0x44);
    memset(mem + o + 0x20, 0, 256);             /* marks by colour, see anim_hit_test */
    memset(mem + o + SCREEN_SOUNDS, 0, 30);             /* sound list */
    memset(mem + o + 0x154, 0, 0x18);
    screen_set_scroll(g_screen, 0, 2);
    U32(o + 8) = 0;
    memset(mem + o + 0x122, 0, 0x32);
    U32(o + 0x14) = mem_alloc(64000);
    if (!U32(o + 0x14)) fatal_message(0xA7, 0x4E, 0x801EC /* "backover.cpp" */);
    return o;
}

/* Destroy a screen: let its sounds finish, end its objects, release everything it loaded. */
gptr backdrop_free(gptr o) {
    U32(g_screen_unused) = 0;
    if (U8(g_sound_ready)) voices_finish();
    for (int i = ARENA_OBJECTS - 1; i >= 0; i--) arena_object_end(ARENA_OBJECT(o, i) + 0x63FC);
    mem_free(U32(o + 0x14));
    U32(o + 0x14) = 0;
    sounds_unload();
    lang_string(0);
    return call_guest(w_array_destroy, o + 0x18C, 50, TYPE_BUTTON, 0) - 0x18C;
}

/* A screen's or an object's running animation has come to an end (`o` is the object itself, that
   is, ARENA_OBJECT() + 0x63FC): start its successor or deactivate it.
     +0x34  its animation is a robot's move: continue with the move's successor (+0x1F4), or stop
            once the move's length is reached;
     +0x2E  its animation is a screen button (bits 6..13): the same with the button's successor;
     +0x38  a text: free it and pay out its score (+0x40) to the player on that side. */
void arena_object_end(gptr o) {
    if (U8(g_replay_flags) & 2) return;
    ICOUNT(43);
    if (U32(o + 0x38) && !(U8(o + 0x33) & 1)) {
        call_guest(w_free, U32(o + 0x38), 0, 0, 0);
        U32(o + 0x38) = 0;
        U8(o + 0x2A) &= 0xFE;
        if (U32(o + 0x40)) U32(I32(o) < 100 << 8 ? 0x87250 : 0x87254) += U32(o + 0x40) * 100;
        U32(o + 0x40) = 0;
        return;
    }
    gptr move = U32(o + 0x34);
    if (move && U32(g_player1) && U32(g_player2)) {
        uint32_t owner = U8(o + 0x28) & 3;
        if (U8(move + 0x1F4) && owner) {
            gptr next = U32(g_player1 + 4 * (owner - 1)) + 0x970 + U8(move + 0x1F4) * 0x230u;
            ICOUNT(32);
            U16(o + 0x3C) = 0;
            U32(o + 0x34) = next;
            U8(0x8726A) = (uint8_t)(owner - 1);
            I32(0x84988) = I16(next);
            I32(0x8498C) = I16(next + 2);
            move_run_script(next, 0);
            U8(next + 0x222) = 0x10;
        } else if (I16(o + 0x3C) >= I16(move + 0x1C8)) {
            U8(o + 0x2A) &= 0xFE;
        }
    } else if (U16(o + 0x2E) & 0x3FC0) {
        gptr b = U32(g_buttons) + ((U16(o + 0x2E) >> 6) & 0xFFu) * 0x1F8;
        if (U8(b + 0x368) & 0x40) {
            if (I16(o + 0x3C) >= I16(b + 0x354)) U8(o + 0x2A) &= 0xFE;
            uint32_t next = U8(b + 0x37E);
            ICOUNT(next ? 30 : 6);
            if (next) {
                U16(o + 0x2E) = (uint16_t)((U16(o + 0x2E) & 0xC03F) | next << 6);
                U16(o + 0x3C) = 0;
                anim_run_script(U32(g_buttons) + 0x18C + next * 0x1F8, 0);
            }
        }
    }
    U16(o + 0x22) = 0;
    U8(o + 0x33) &= 0xFE;
    U32(o + 0x38) = 0;
}

/* End every arena object that has flag 0x10 of +0x6424. */
void arena_objects_end_flagged(gptr arena) {
    ICOUNT(1414);
    for (int i = 0; i < ARENA_OBJECTS; i++)
        if (U8(ARENA_OBJECT(arena, i) + 0x6424) & 0x10) arena_object_end(ARENA_OBJECT(arena, i) + 0x63FC);
}

/* The object's drawing layer, bits 5..8 of +0x6424. Lower ones give way to higher ones. */
static uint32_t object_layer(gptr o) { return (U16(o + 0x6424) >> 5) & 0xF; }

static bool object_matches(gptr o, uint32_t kind, gptr owner) {
    return (kind && object_kind(o) == kind) || (owner && U32(o + OBJ_OWNER) == owner);
}

/* The slot for a new object of `layer`: a free one, else the last of a lower layer, else the
   oldest (+0x6420, its age) of the same layer or below. 0 = none. */
static int32_t object_slot(gptr arena, uint32_t layer) {
    bool particles = false;
    for (int32_t i = 1; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT(arena, i);
        object_cost(arena, o + OBJECT_BASE, 7);
        if (!(U8(o + OBJ_FLAGS) & 1)) return i;
        particles |= object_is_particle(arena, o + OBJECT_BASE);
    }
    int32_t slot = 0, oldest = 0;
    if (particles) cost_free_begin();                   /* without them there would be a free one */
    for (int32_t i = ARENA_OBJECTS - 1; i >= 1 && !slot; i--) {
        ICOUNT(13);
        if (object_layer(ARENA_OBJECT(arena, i)) < layer) slot = i;
    }
    for (int32_t i = ARENA_OBJECTS - 1, lower = slot; i >= 1 && !lower; i--) {
        gptr o = ARENA_OBJECT(arena, i);
        ICOUNT(16);
        if (object_layer(o) > layer || I32(o + 0x6420) <= oldest) continue;
        slot = i;
        oldest = I32(o + 0x6420);
    }
    if (particles) cost_free_end();
    return slot;
}

/* Put an object into the arena at (x, y): animation `kind` of the arena, or with an `owner` one
   of a robot's moves, or `script` for the animation. `layer` is 1..15 (0 = 10); 100 first ends
   all objects of the same kind or owner, 101 only those at the same place. Returns the object's
   index, or 0 when the arena has no such animation or there is no room. */
int32_t arena_object_add(gptr arena, int32_t x_arg, int32_t y_arg, uint32_t kind_arg, gptr owner, gptr script, uint32_t layer_arg) {
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg;
    uint32_t kind = (uint8_t)kind_arg, layer = (uint8_t)layer_arg;
    ICOUNT(28);
    if (kind && !owner && !(U8(arena + kind * 0x1F8 + 0x368) & 0x40)) return 0;
    if (!kind && !owner && !script) return 0;
    if (layer == 100 || layer == 101)
        for (int32_t i = 0; i < ARENA_OBJECTS; i++) {
            gptr o = ARENA_OBJECT(arena, i);
            ICOUNT(20);
            if (layer == 101 && (I32(o + 0x63FC) != x || I32(o + 0x6400) != y)) continue;
            if (object_matches(o, kind, owner)) U8(o + OBJ_FLAGS) &= 0xFE;
        }
    if (!layer) layer = 10;
    int32_t slot = object_slot(arena, layer);
    if (!slot) return 0;
    ICOUNT(162);

    gptr o = ARENA_OBJECT(arena, slot), object = o + 0x63FC;
    arena_object_end(object);
    U16(object + 0x22) = 0;
    if (U32(object + 0x38)) arena_object_end(object);
    if (script) {
        uint32_t len = (uint32_t)strlen(gstr(script));
        ICOUNT(30 + 6 * len);
        U32(object + 0x38) = mem_alloc(len + 1);
        U16(object + 0x22) = 0x2000;
        if (!U32(object + 0x38)) fatal_message(0xA7, 0x1CD, 0x801DC /* "backdrop.cpp" */);
        gstrcpy(U32(object + 0x38), script);
    }
    U8(o + 0x6429) &= 0xF5;
    U8(o + OBJ_FLAGS) &= 0x3F;
    U8(o + 0x641D) = (uint8_t)(random_below(255) - 127);
    U8(o + 0x6424) &= 0xF0;
    U8(o + OBJ_KIND) &= 0xC0;
    U16(o + 0x642E) &= 0xFC7F;
    U32(o + OBJ_OWNER) = owner;
    if (owner) U8(owner + 0x222) = 0x10;                /* one step in total, none left */
    U8(o + 0x641C) = 0;
    memset(mem + o + 0x640C, 0, 16);
    U8(o + 0x642C) = (U8(o + 0x642C) & 0xC0) | 0x1B;
    U8(o + 0x642F) &= 0xE3;
    I32(o + 0x63FC) = x * 256;                          /* 24.8 fixed point */
    I32(o + 0x6400) = y * 256;
    U16(o + 0x6438) = 0;
    U16(o + 0x643A) = 0xFFFF;
    U32(o + 0x6420) = 0;
    U16(o + OBJ_KIND) = (uint16_t)((U16(o + OBJ_KIND) & 0xC03F) | kind << 6);
    U16(o + 0x6424) = (uint16_t)((U16(o + 0x6424) & 0xFE0F) | (layer & 0xF) << 5);
    U8(o + OBJ_FLAGS) = (U8(o + OBJ_FLAGS) & 0xC3) | 1;
    return slot;
}

/* An arena hazard (a screen button with its animation) hits a robot at the point found by
   anim_hit_test. The hit is carried out by a temporary move with the hazard's damage and text;
   robots with flag 0x10 of +0x941 or in state 2 are not hurt. */
void hazard_hit(gptr button, gptr har) {
    gptr move = stack_alloc(0x230 + 8);
    if (FIXED) gmemset(move, 0, 0x230);     /* move_init leaves some fields alone, such as its number */
    move_init(move);
    U8(move + 0x1F5) = U8(button + 0x1F0);
    U8(move + 0x1F1) = 10;
    str_assign(move + 0x210, U32(button + 0x1E4));
    U8(button + 0x1F4) |= 8;
    U32(g_freeze) = 40;
    if (!(U8(har + 0x941) & 0x10) && U8(har + 0x4C) != 2) {
        I32(har + 0x80) = I16(0x8E4E4);
        U8(har + 0x941) &= 0xDF;
        I32(har + 0x84) = I16(0x8E4E6);
        har_hit(har, move, 1);
        U32(har + 0x96C) = 0;
    }
    move_free(move);
    stack_free(0x230 + 8);
}

/* Scatter `count` pieces of scrap over `width` pixels around (x, y). With more than 3, some are
   large ones (animation 25 instead of 26). The random numbers restart from the network frame
   number, so both sides of a network game see the same. */
void arena_spawn_scrap(int32_t x, int32_t y, uint32_t count_arg, uint32_t width_arg) {
    int32_t count = (uint8_t)count_arg, width = (uint8_t)width_arg;
    U32(g_rand_seed_count) = U32(g_net_frame);
    random_seed(0);
    cost_free_begin();
    for (int16_t i = 0; i < count; i++) {
        int32_t at = i * width / count + (int32_t)random_below((uint32_t)(width / count + 1)) + (int16_t)x;
        at = (int16_t)((int16_t)at - width / 2);
        bool large = !((int32_t)random_below(10) > count || count <= 3);
        int32_t at_y = (int16_t)((int32_t)random_below(6) + y - 3);
        int16_t index = (int16_t)arena_object_add(U32(g_buttons), at, at_y, large ? 25 : 26, 0, 0, 2);
        if (!index) continue;
        gptr o = ARENA_OBJECT(U32(g_buttons), index);
        uint32_t bounces = random_below(3) + 1;
        U8(o + 0x642F) &= 0xE3;
        U16(o + 0x642E) |= (uint16_t)((bounces & 7) << 10);
    }
    cost_free_end();
    U32(g_rand_seed_count) = U32(g_net_frame);
    random_seed(0);
}

/* In a network game or a recording, announce the checksum of the arena in use (`name` tells
   whether `arena` is it), which is also stored at its start. */
void arena_send_checksum(gptr arena, gptr name) {
    if (strcmp(gstr(U32(g_arena_files + 4 * arena_base())), gstr(name))) return;
    if (!U8(g_net_mode) && !U8(g_recording) && !U8(g_playing)) return;
    gptr data = stack_alloc(8);
    U8(data + 4) = 3;
    U32(data) = U32(arena) = screen_checksum(arena);
    if (!U8(g_playing)) event_send(0x12, U8(g_local_player), data);
    stack_free(8);
}

/* ---- a frame of the arena -------------------------------------------------------------------
   These functions take a pointer to the object itself, 0x63FC into its slot in the arena. */
enum { WALL_LEFT = 10, WALL_RIGHT = 310, GROUND = 190 };

/* Keep an object on the robot it belongs to. Returns the robot's current sprite. */
static int32_t object_follow(gptr o, gptr har, uint8_t second) {
    ICOUNT(38);
    uint8_t move = U8(har + 0x4C);
    U32(o + OBJECT_X) = U32(har + 0xA8);
    U32(o + OBJECT_Y) = U32(har + 0xAC);
    U16(o + OBJECT_TIMING) = (uint16_t)((U16(o + OBJECT_TIMING) & 0xFF7F) | (U16(har + 0x6C) & 1) << 7);
    if (move != 9 || U8(har + 0x941) & 0x80) U8(o + OBJECT_FLAGS) &= 0xFE;
    U8(0x8726A) = second;
    har_run_move_script(har, move, I16(har + 0x98));
    return U16(har + 0x970 + U8(har + 0x4C) * 0x230u + 0x1DC) & 0x1F;
}

/* Sound of an object hitting something, louder the faster it is. */
static void object_hit_sound(gptr o, int32_t pitch) {
    int32_t x = I32(o + OBJECT_X) >> 8;
    screen_play_sound(U32(g_buttons), 10, x, (uint32_t)(abs(I32(o + OBJECT_SPEED_X) >> 8) * 3), 5, pitch);
}

/* Move an arena object by one tick: its speed, gravity, the walls and the ground. */
void arena_object_move(gptr o) {
    ICOUNT(18);
    if (U8(g_replay_flags) & 2) return;
    U32(o + OBJECT_AGE)++;
    if (U8(o + OBJECT_TIMING + 1) & 1) return;
    ICOUNT(75);
    U32(o + OBJECT_X) += U32(o + OBJECT_SPEED_X) + U32(o + OBJECT_MOVE_X);
    U32(o + OBJECT_Y) += U32(o + OBJECT_SPEED_Y) + U32(o + OBJECT_MOVE_Y);
    if (!(U8(o + OBJECT_TIMING) & 0x80)) U16(o + OBJECT_FRAME)++;
    if ((U8(o + OBJECT_TIMING + 1) & 0x1C) && random_below(U16(o + OBJECT_TIMING) >> 10 & 7) == 1) U16(o + OBJECT_FRAME)++;
    if (U8(o + OBJECT_GRAVITY)) ICOUNT(100), U32(o + OBJECT_SPEED_Y) += U8(o + OBJECT_GRAVITY) * 256u / 100;

    /* on a robot: the first ten ticks of the animation repeat, or the next ones for some sprites */
    int32_t sprite = 0;
    if (U8(o + OBJECT_FLAGS) & 4) sprite = object_follow(o, U32(g_player1), 0);
    if (U8(o + OBJECT_FLAGS) & 0x10) sprite = object_follow(o, U32(g_player2), 1);
    if (U8(o + OBJECT_FLAGS) & 0x14) {
        int32_t from = sprite == 11 ? 10 : sprite >= 12 && sprite <= 14 ? 20 : 0;
        while (I16(o + OBJECT_FRAME) >= from + 10) U16(o + OBJECT_FRAME) -= 10, ICOUNT(6);
        if (I16(o + OBJECT_FRAME) < from) U16(o + OBJECT_FRAME) += 10;
    }

    for (int side = 0; side < 2; side++) {               /* the walls */
        int32_t x = I32(o + OBJECT_X) >> 8;
        if (side ? x <= WALL_RIGHT : x >= WALL_LEFT) continue;
        if (!(U8(o + OBJECT_FLAGS) & 0x40) || !U16(o + OBJECT_FRAME)) continue;
        ICOUNT(29);
        U32(o + OBJECT_X) = (side ? WALL_RIGHT : WALL_LEFT) << 8;
        if (U8(o + OBJECT_BOUNCE) & 8) {
            object_hit_sound(o, 0);
            U32(o + OBJECT_SPEED_X) = -U32(o + OBJECT_SPEED_X);
        } else {
            arena_object_end(o);
        }
    }

    if (I32(o + OBJECT_Y) >> 8 > GROUND && (U8(o + OBJECT_BOUNCE) & 2 || U8(o + OBJECT_LAYER) & 0x10) && U16(o + OBJECT_FRAME)) {
        if (U8(o + OBJECT_GRAVITY) && I32(o + OBJECT_SPEED_Y) > 1075) {
            ICOUNT(250);
            U32(o + OBJECT_Y) = U8(g_cheat_8b93e) ? 0 : GROUND << 8;
            I32(o + OBJECT_SPEED_Y) = -(I32(o + OBJECT_SPEED_Y) / 2);
            I32(o + OBJECT_SPEED_X) = I32(o + OBJECT_SPEED_X) / 2;
            if (I32(o + OBJECT_X) >= 0 && I32(o + OBJECT_X) >> 8 < 320) object_hit_sound(o, (int32_t)random_below(40) - 20);
        } else {
            ICOUNT(17);
            U32(o + OBJECT_Y) = GROUND << 8;
            if (!(U8(o + OBJECT_BOUNCE) & 8)) {
                arena_object_end(o);
            } else if (U32(o + OBJECT_SCRIPT)) {         /* comes to rest */
                U8(o + OBJECT_GRAVITY) = 0;
                U32(o + OBJECT_SPEED_Y) = 0;
                U32(o + OBJECT_SPEED_X) = 0;
                U8(o + OBJECT_BOUNCE) &= 0xF7;
                if (U8(U32(o + OBJECT_SCRIPT) + 0x1F4)) arena_object_end(o);
                else U16(o + OBJECT_FRAME) = 25;
            }
        }
    }
    if (I32(o + OBJECT_Y) < 0 && U8(o + OBJECT_BOUNCE) & 2) {
        U32(o + OBJECT_Y) = 1 << 8;
        U32(o + OBJECT_SPEED_Y) = 0;
        arena_object_end(o);
    }
}

/* A robot touches the arena at (x, y) in the way `kind`: every object of that kind there which
   belongs to no robot takes the colours of `player` (1, 2; 0 = keeps its own), and leaves another
   object behind or turns into one, as its animation says (+0x37D, +0x37E). */
void arena_hit_objects(gptr arena, int32_t x_arg, int32_t y_arg, uint32_t kind_arg, uint32_t player_arg) {
    uint32_t kind = (uint8_t)kind_arg;
    uint8_t player = (uint8_t)player_arg;
    ICOUNT(25);
    for (int32_t i = 0; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT(arena, i), button = arena + kind * 0x1F8;
        ICOUNT(8);
        if (!(U8(o + OBJ_FLAGS) & 1)) continue;
        object_cost(arena, o + OBJECT_BASE, 3);
        if (U32(o + OBJ_OWNER)) continue;
        object_cost(arena, o + OBJECT_BASE, 7);
        if (object_kind(o) != kind) continue;
        ICOUNT(30);
        gptr sprite = button + 0x18C + 0x0C + (U16(button + 0x368) & 0x1Fu) * 16;
        if (!sprite_hit_test(sprite, (int16_t)x_arg - (I32(o + 0x63FC) >> 8), (int16_t)y_arg - (I32(o + 0x6400) >> 8))) continue;
        ICOUNT(37);
        if (player) U16(o + 0x6424) = (uint16_t)((U16(o + 0x6424) & 0xFFFC) | (player & 3));
        if (U8(button + 0x37D)) {
            ICOUNT(17);
            int32_t added = (int16_t)arena_object_add(arena, (int16_t)(I32(o + 0x63FC) >> 8), (int16_t)(I32(o + 0x6400) >> 8),
                                                      U8(button + 0x37D), 0, 0, 15);
            gptr new = ARENA_OBJECT(arena, added);
            if (added) ICOUNT(10), U16(new + 0x6424) = (uint16_t)((U16(new + 0x6424) & 0xFFFC) | (player & 3));
        }
        button = arena + object_kind(o) * 0x1F8;         /* another one if the new object took this one's place */
        if (U8(button + 0x37E)) {
            ICOUNT(10);
            U16(o + 0x6438) = 0;
            U16(o + OBJ_KIND) = (uint16_t)((U16(o + OBJ_KIND) & 0xC03F) | U8(button + 0x37E) << 6);
        }
    }
}

/* Start the animation of screen button `b` over; style 0xFE picks one of its ten scripts. */
static void hazard_start(gptr b) {
    ICOUNT(12);
    U8(b + 0x380) = (U8(b + 0x380) | 1) & 0xF7;
    U16(b + 0x374) = 0;
    if (U8(b + 0x376) != 0xFE) return;
    gptr script;
    do {
        ICOUNT(17);
        script = U32(b + 0x32C + random_below(10) * 4);
    } while (strlen(gstr(script)) <= 2);
    anim_set_script(b + 0x18C, script);
}

/* Once a frame: the arena's music and sound, robots touching its objects, and its 50 animated
   buttons, of which those in a group (+0x37C) are hazards. They start at random, one time in
   +0x37A, and hurt a robot they touch. */
void arena_update_hazards(gptr arena) {
    ICOUNT(18);
    if (U8(g_replay_flags) & 2) return;
    screen_music_start();
    sound_update();
    gptr har1 = U32(g_player1), har2 = U32(g_player2);
    if (har1 && har2) {                                  /* the second test reads har1, too, as in the original */
        ICOUNT(25);
        uint8_t kind1 = U8(har1 + 0x910);
        if (kind1 && !(kind1 & 0x80)) arena_hit_objects(arena, I16(har1 + 0x914), I16(har1 + 0x918), kind1, 1);
        uint8_t kind2 = U8(har2 + 0x910);
        if (kind2 && !(U8(har1 + 0x910) & 0x80)) arena_hit_objects(arena, I16(har2 + 0x914), I16(har2 + 0x918), kind2, 2);
    }
    for (int32_t i = 0; i < 50; i++) {
        gptr b = arena + (uint32_t)i * 0x1F8, anim = b + 0x18C;
        ICOUNT(50);
        if (U8(b + 0x380) & 1) {
            ICOUNT(6);
            if (++I16(b + 0x374) >= I16(b + 0x354)) {
                ICOUNT(9);
                U8(b + 0x379) = 0;
                U8(b + 0x380) &= 0xFE;
                U16(b + 0x374) = 0;
                if (U8(b + 0x376) == 0xFF) U8(b + 0x380) |= 1;       /* repeats for ever */
            }
        }
        bool lucky = random_below(U16(b + 0x37A)) == 0, over = U32(0x8E4BC) || U32(0x8E4C0);
        bool allowed = U8(b + 0x37C) ? (U8(g_options) & 0x10) && !over : (U8(g_options) & 0x80) && (i || !over);
        if (allowed && !(U8(b + 0x380) & 1) && U16(b + 0x37A) && lucky) hazard_start(b);

        if (!(U8(b + 0x380) & 1) || !U8(b + 0x37C) || U8(b + 0x380) & 8) continue;
        ICOUNT(24);
        U32(0x84988) = (uint32_t)(int32_t)I16(b + 0x18C);
        U32(0x8498C) = (uint32_t)(int32_t)I16(b + 0x18E);
        anim_run_script(anim, I16(b + 0x374));
        int32_t hit = anim_hit_test(anim, I16(b + 0x18C), I16(b + 0x18E), U16(b + 0x374), 0, 0);
        if (!hit || U32(0x8E4C0) || U32(0x8E4BC)) continue;
        ICOUNT(18);
        gptr har = U32(g_player1 + (uint32_t)(hit - 1) * 4), opponent = U32(har + 0xF8);
        I32(opponent + 0x80) = I16(0x8E4E4);
        I32(opponent + 0x84) = I16(0x8E4E6);
        hazard_hit(anim, har);
    }
}

/* ---- drawing a frame of the fight ------------------------------------------------------------ */

/* Show how long a frame takes in the border colour, for the developers. */
void debug_border(uint8_t r, uint8_t g, uint8_t b) {
    if (!U16(g_debug_border)) return;
    ICOUNT(10);
    io_out8(0x3C8, 0);
    io_out8(0x3C9, r);
    io_out8(0x3C9, g);
    io_out8(0x3C9, b);
}

/* How the Stadium's lamps light a robot by where it is: brightest on the ground in the middle of the arena, darker towards the
   walls and in the air. Below 0 it is in the dark. */
int32_t robot_light(gptr har) {
    int32_t from_wall = abs(160 - abs(160 - (I32(har + 0xA8) >> 8))), height = abs(GROUND - (I32(har + 0xAC) >> 8));
    int32_t level = (from_wall >> 1) - (height >> 1) - 30;
    return level < -41 ? -41 : level;
}

/* Light a robot's colours. */
static void tint_by_place(gptr har, uint32_t first, uint32_t count) {
    ICOUNT(50);
    int32_t level = robot_light(har);
    uint32_t light = level > 0 ? 0x35 : 1;
    palette_tint(g_screen, light, light, light, abs(level), first, count, 1);
}

/* Columns that a shake has uncovered while the frame was being drawn. A move's "bl" shakes the screen when the frame buffer
   has only the background: the original copies that, and what isn't drawn anew in every frame, such as the names at the
   top, keeps a hole there. So they are copied once the frame is complete. */
static struct { int32_t from, to; } columns[8];         /* two robots, two tags, two ranges each */
static uint32_t column_ranges;

static void columns_show_later(int32_t from, int32_t to) {
    if (from >= to || column_ranges == sizeof columns / sizeof *columns) return;
    columns[column_ranges].from = from;
    columns[column_ranges++].to = to;
}

/* Copy them to the screen, but nothing out of view, where it stays black. */
static void columns_show(void) {
    enum { LINES = 200 };
    int32_t left = I16(g_clip), right = I16(g_clip + 4);
    for (uint32_t i = 0; i < column_ranges; i++) {
        int32_t from = columns[i].from > left ? columns[i].from : left, to = columns[i].to < right ? columns[i].to : right;
        for (uint32_t row = 0; row < LINES && to > from; row++) {
            uint32_t at = row * SCREEN_PITCH + (uint32_t)from;
            gmemcpy(U32(g_back_buffer) + at, U32(g_frame_buffer) + at, (uint32_t)(to - from));
        }
    }
    column_ranges = 0;
}

/* Draw a frame of the fight: background, both robots and all objects. The random numbers start
   from the frame number, so that both sides of a network game see the same. */
void fight_frame_draw(void) {
    ICOUNT(45);
    debug_border(0x3F, 0, 0x3F);
    uint8_t mode = (uint8_t)arena_base();
    if (mode == 3) U8(g_replay_flags) &= 0xFB;
    random_seed(U32(g_net_frame) - 1);
    drawing_fight = true;
    heat_robots();
    if (particles_smooth()) particles_frame_begin();
    screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
    har_animate(U32(g_player1), 30);
    har_animate(U32(g_player2), 31);
    debug_border(0, 0, 0x3F);
    if (U8(g_video_options) & 1) {
        if (mode && (mode != 3 || !(U8(g_options) & 0x80))) {
            ICOUNT(18);
            palette_tint(g_screen, 0, 0, 1, 1, 0x01, 0x30, 1);
            palette_tint(g_screen, 0, 0, 1, 1, 0x30, 0x30, 1);
        } else if (!mode && U8(g_options) & 0x80) {
            tint_by_place(U32(g_player1), 0x01, 0x2F);
            tint_by_place(U32(g_player2), 0x30, 0x30);
        }
    }
    sand_draw();
    draw_list_draw(U32(g_anim_table), 0x1E5C0 /* status_draw */);
    drawing_fight = false;
    columns_show();
    random_seed(U32(g_net_frame) - 2);
    arena_update_hazards(U32(g_buttons));
    debug_border(0x3F, 0, 0);
}

/* Draw a frame of the fight and show it. */
void fight_frame_show(void) {
    ICOUNT(7);
    fight_frame_draw();
    screen_present_all();
    frame_present();
    anim_table_new_frame(U32(g_anim_table));
}

/* Set up the screen of a fight between two robots: load the arena chosen and both robot files. Without
   robots only an empty screen is made, for the mech lab. */
void arena_start(gptr har1, gptr har2) {
    ICOUNT(90);
    backdrop_replace(0x2F, 0x80198 /* "afover.cpp" */);
    gptr arena = U32(g_buttons);
    uint32_t hazards = U8(g_arena_variation) & 0xF;
    if (U8(g_arena) == ARENA_ICE_PIT) hazards = 2;          /* the palette for Ice */
    if (U8(g_hidden_opponent) == 1) hazards = 1;
    if (U8(g_hidden_opponent) == 2) hazards = 2;
    U16(arena + 0x120) = (uint16_t)((U16(arena + 0x120) & 0xFF87) | hazards << 3);
    bool fight = har1 && har2;
    if (fight) {
        ICOUNT(33);
        for (uint32_t second = 0; second < 2; second++) {
            int32_t model = I16(U32(second ? g_pilot2 : g_pilot1) + 0x1A) >> 8;
            if (second) U16(g_color_shift) = 0x30;
            har_load(second ? har2 : har1, U32(g_robot_files + (uint32_t)model * 4), second, (uint32_t)model);
        }
        U8(har1 + 0x943) &= 0xBF;
        U16(g_color_shift) = 0;
        poses_prepare(har1);
        poses_prepare(har2);
        U8(har2 + 0x943) |= 0x40;                           /* the second player's */
        backdrop_load(U32(g_arena_files + arena_base() * 4u) /* "arena0.bk".. */);
        if (U8(g_arena) == ARENA_ICE_PIT) ice_pit_prepare(U32(g_buttons));
        if (U8(g_arena) == ARENA_DANGER_ROOM) spikes_prepare(U32(g_buttons));
        if (U8(g_arena) == ARENA_FIRE_PIT) flames_prepare(U32(g_buttons));
        if (U8(g_arena) == ARENA_DESERT) fields_prepare(U32(g_buttons));
    }
    U8(g_skip_unsaved) = 1;
    U16(0x8E498) = 320;
    U8(U32(g_controls) + 0x414) = 0;
    U32(0x8E48C) = U32(g_frame_buffer);
    U16(0x8E49A) = 200;
    if (fight) {
        ICOUNT(27);
        gptr pilot1 = U32(g_pilot1), pilot2 = U32(g_pilot2);
        arena = U32(g_buttons);
        U8(arena + 0x120) |= 1;
        U16(0x8E490) = 1;
        U16(har2 + 0x940) &= 0xDFFD;
        U16(pilot1 + 0x108) = U16(pilot1 + 0x10A);
        U16(pilot2 + 0x108) = U16(pilot2 + 0x10A);
        U8(har2 + 0x940) |= 2;
        U32(har1 + 0xF8) = har2;
        U32(har2 + 0xF8) = har1;
        frame_restore(arena);
        anim_table_new_frame(U32(g_anim_table));
        screen_collect_drawings(U32(g_buttons), U32(g_anim_table));
        draw_list_draw(U32(g_anim_table), 0);
    }
    draw_list_clear();
    U16(g_draw_flags) = 0;
}

/* A row of lamps (arena objects of kind LAMP_KIND) from `x` on, one for each round needed to win, the
   first `won` of them lit. */
static void round_lamps(int32_t x, int32_t y, int32_t step, int32_t won) {
    enum { LIT = 0x0E };
    int32_t last = (U16(g_options2) >> 1) & 3;
    for (int32_t i = 0; i <= last; i++, x += step) {
        ICOUNT(35);
        gptr arena = U32(g_buttons);
        int32_t slot = (int16_t)arena_object_add(arena, (int16_t)x, y, LAMP_KIND, 0, 0, 10);
        if (!slot) continue;
        gptr o = ARENA_OBJECT(arena, slot);
        if (i < won) U16(o + OBJ_FRAME) = LIT;
        U8(o + 0x642C) = (U8(o + 0x642C) & 0xC0) | 0x14;
    }
}

/* Show the rounds both players have won, in the original between their health bars. As the pilots' faces are there now, they are below
   the bars instead, from the ends next to the faces outwards. Tournaments have none. */
void round_lamps_show(void) {
    ICOUNT(19);
    if (U8(g_match_kind) != 2) return;
    ICOUNT(15);
    arena_objects_disable(U32(g_buttons), LAMP_KIND, 0);
    U16(g_draw_flags) = 0;
    U8(g_draw_level) = 0xFF;
    if (portraits_in_match()) {
        enum { INNER1 = 104 - 4, INNER2 = 216 + 4, BELOW = 23, APART = 10 };    /* the bars' ends, and half a lamp */
        round_lamps(INNER1, BELOW, -APART, I16(g_rounds_won1));
        round_lamps(INNER2, BELOW, APART, I16(g_rounds_won2));
        return;
    }
    round_lamps(0x70, 8, 10, I16(g_rounds_won1));
    round_lamps(0xD0, 8, -10, I16(g_rounds_won2));
}

/* Take the picture for the newspaper: draw the fight without its numbers and shrink the part with both
   robots, whose colours are 0 to 95, to 140 x 100 pixels in g_scores_buffer, the background in grey. */
void fight_photo_take(void) {
    enum { WIDTH = PHOTO_WIDTH, HEIGHT = PHOTO_HEIGHT, ROBOT_COLORS = PHOTO_ROBOT_COLORS, SCREEN_LINES = 200 };
    ICOUNT(60);
    U8(U32(g_font) + 0x1C) |= 2;
    U8(g_replay_flags) |= 2;
    particles_for_photo(true);
    fight_frame_draw();
    particles_for_photo(false);
    palette_present(g_screen);
    anim_table_new_frame(U32(g_anim_table));
    U8(g_replay_flags) &= 0xFD;
    U8(U32(g_font) + 0x1C) &= 0xFD;

    int32_t x0 = SCREEN_PITCH - 1, x1 = 0, y0 = SCREEN_LINES - 1, y1 = 0;
    ICOUNT(SCREEN_PITCH / 2 * SCREEN_LINES / 2 * 16);
    for (int32_t x = 0; x < SCREEN_PITCH; x += 2)
        for (int32_t y = 0; y < SCREEN_LINES; y += 2) {
            if (U8(U32(g_frame_buffer) + (uint32_t)(y * SCREEN_PITCH + x)) >= ROBOT_COLORS) continue;
            if (x > x1) x1 = x;
            if (x < x0) x0 = x;
            if (y > y1) y1 = y;
            if (y < y0) y0 = y;
        }
    if (x0 > x1) { int32_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int32_t t = y0; y0 = y1; y1 = t; }

    int32_t scale = (x1 - x0) * 256 / WIDTH, scale_y = (y1 - y0) * 256 / HEIGHT;     /* screen pixels per pixel, 24.8 */
    if (scale_y > scale) scale = scale_y;
    for (int32_t bottom = (scale * HEIGHT >> 8) + y0; bottom >= SCREEN_LINES; bottom--) y0--;
    for (int32_t right = (scale * WIDTH >> 8) + x0; right >= SCREEN_PITCH && x0 >= 0; right--) x0--;

    ICOUNT(WIDTH * 12 + HEIGHT * (25 + WIDTH * 28));
    for (int32_t row = 0; row < HEIGHT; row++) {
        int32_t y = y0 + (scale * row >> 8);
        for (int32_t column = 0; column < WIDTH; column++) {
            int32_t x = x0 + (scale * column >> 8);
            uint8_t color = 0;
            if (y >= 0 && y < SCREEN_LINES && x >= 0 && x < SCREEN_PITCH) {
                color = dents_color((uint32_t)(y * SCREEN_PITCH + x), U8(U32(g_frame_buffer) + (uint32_t)(y * SCREEN_PITCH + x)));
                if (color >= ROBOT_COLORS) color = (uint8_t)((U8(g_shade_table + color) >> 1) + ROBOT_COLORS);
            }
            U8(U32(g_scores_buffer) + (uint32_t)(row * WIDTH + column)) = color;
        }
    }
    news_photo_take(x0, y0, scale);
}

/* Shake the screen: start with (x, y) pixels, or go on with (0, 0). Each direction swings back, to the
   middle, over and to the middle again, a little less each time. (-1, -1) stops it. Nothing happens
   unless the SCREEN SHAKES option is on. Sideways, the columns that come into view are filled in. */
void arena_shake(gptr unused, int32_t x_arg, int32_t y_arg) {
    enum { SHOWN_X = 0x82EAC, SHOWN_Y = 0x82EAE, SIZE_X = 0x82EB0, SIZE_Y = 0x82EB2, STEP_X = 0x82EB4, STEP_Y = 0x82EB5, LINES = 200 };
    (void)unused;
    ICOUNT(17);
    int32_t start_x = (int16_t)x_arg, start_y = (int16_t)y_arg;
    if (!(U8(g_options) & 0x40)) return;
    if (start_x == -1 && start_y == -1) {
        U32(SHOWN_X) = 0;                                /* and SHOWN_Y */
        U32(SIZE_X) = 0;
        U16(STEP_X) = 0;
        return;
    }
    ICOUNT(35);
    if (start_x) U8(STEP_X) = start_x > 0 ? 2 : 0, U16(SIZE_X) = (uint16_t)abs(start_x);
    if (start_y) U8(STEP_Y) = start_y > 0 ? 2 : 0, U16(SIZE_Y) = (uint16_t)abs(start_y);
    int32_t x = 0, y = 0;
    if (U16(SIZE_X)) {
        ICOUNT(25);
        x = U8(STEP_X) == 0 ? -I16(SIZE_X) : U8(STEP_X) == 2 ? I16(SIZE_X) : 0;
        if (++U8(STEP_X) > 3) {
            U16(SIZE_X) -= I16(SIZE_X) > 10 ? 3 : I16(SIZE_X) > 5 ? 2 : 1;
            U8(STEP_X) = 0;
        }
    }
    if (U16(SIZE_Y)) {
        ICOUNT(25);
        y = U8(STEP_Y) == 0 ? -I16(SIZE_Y) : U8(STEP_Y) == 2 ? I16(SIZE_Y) : 0;
        if (++U8(STEP_Y) > 3) {
            U8(STEP_Y) = 0;
            U16(SIZE_Y)--;
        }
    }
    x = (int16_t)x, y = (int16_t)y;
    int32_t shown = I16(SHOWN_X);
    if (x == shown && y == I16(SHOWN_Y)) return;
    screen_set_scroll(g_screen, x, y + 2);
    if (x != shown) {
        ICOUNT(110);
        U16(g_clip) = (uint16_t)(x < 0 ? 0 : x);         /* the columns in view */
        U16(g_clip + 4) = (uint16_t)(x < 0 ? x + SCREEN_PITCH : SCREEN_PITCH);
        int32_t moved = abs(shown - x), first, last;     /* those that weren't, one more than needed */
        if (shown > 0) first = I16(g_clip), last = first + moved;
        else last = I16(g_clip + 4), first = last - moved;
        /* Out of view, one side is black and the other shows the frame. */
        int32_t black_from = x > 0 ? 0 : x + SCREEN_PITCH, black_to = x > 0 ? x : SCREEN_PITCH;
        int32_t seen_from = 0, seen_to = -x;
        if (x > 0) seen_from = SCREEN_PITCH - x, seen_to = SCREEN_PITCH;
        ICOUNT(LINES * 73);
        bool incomplete = FIXED && drawing_fight;        /* the frame has only its background yet */
        if (incomplete) {
            columns_show_later(first, last + 1);
            columns_show_later(seen_from, seen_to);
        }
        for (int32_t row = 0; row < LINES && !incomplete; row++) {
            gptr back = U32(g_back_buffer) + (uint32_t)(row * SCREEN_PITCH), front = U32(g_frame_buffer) + (uint32_t)(row * SCREEN_PITCH);
            if (last - first + 1 > 0) gmemcpy(back + (uint32_t)first, front + (uint32_t)first, (uint32_t)(last - first + 1));
        }
        for (int32_t row = 0; row < LINES && black_to > black_from; row++)
            gmemset(U32(g_back_buffer) + (uint32_t)(row * SCREEN_PITCH + black_from), 0, (uint32_t)(black_to - black_from));
        for (int32_t row = 0; row < LINES && seen_to > seen_from && !incomplete; row++)
            gmemcpy(U32(g_back_buffer) + (uint32_t)(row * SCREEN_PITCH + seen_from),
                    U32(g_frame_buffer) + (uint32_t)(row * SCREEN_PITCH + seen_from), (uint32_t)(seen_to - seen_from));
        if (I16(g_clip) < 0) U16(g_clip) = 0;
        if (I16(g_clip + 4) >= SCREEN_PITCH) U16(g_clip + 4) = SCREEN_PITCH;
    }
    U16(SHOWN_X) = (uint16_t)x;
    U16(SHOWN_Y) = (uint16_t)y;
}
