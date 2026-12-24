/* com.cpp - messages about what the players do, to the other machine of a network game or into a recording, rewritten from
 * the recompiled code. src/netlib.c has the library that exchanges them, src/talk.c the windows of a network game. */
#include "float.h"
#include "har.h"
#include "icepit.h"

/* A message (0x10 bytes) and its types. */
enum { MSG_TYPE = 0x04 /* uint8 */, MSG_PLAYER = 0x05 /* uint8: number of the player, HAR_PLAYER */, MSG_TIME = 0x08 /* g_net_frame */, MSG_DATA = 0x0C /* gptr */ };
enum { MSG_INPUT = 2, MSG_ROBOTS = 6, MSG_EVENT = 10, MSG_FRAME = 11, MSG_KEY = 14, MSG_OPTIONS = 15, MSG_WAITS = 16, MSG_READY = 17,
       MSG_CHECKSUM = 18, MSG_SHAREWARE = 19, MSG_COLORS = 20, MSG_COLOR_NUMBERS = 21 };

/* Reset a message header. */
void netmsg_init(gptr msg) {
    ICOUNT(10);
    U32(msg + 0x0C) = 0;
    U8(msg + 4) = 0;
    U8(msg + 5) = 0;
    U32(msg + 8) = 0;
    U8(msg) &= 0xFE;
}

/* Append a message to the recording file `fd`: its time stamp, type, the player it concerns
   (for message types that concern one) and its payload, whose size depends on the type. */
void netmsg_record(gptr msg, uint32_t fd) {
    ICOUNT(20);
    uint8_t type = U8(msg + 4);
    if (type != 2 && type != 5 && type != 6 && type != 0x12 && type != 0x0A && type != 3) return;
    ICOUNT(35);
    gptr player = stack_alloc(4);      /* not initialised when no player matches, as in the original */
    for (uint8_t i = 0; i < 2; i++) {
        gptr p = U32(g_player1 + 4 * i);
        if (p && U8(p + 0x969) == U8(msg + 5)) U8(player) = i;
    }
    call_guest(w_write, fd, msg + 8, 4, 0);
    call_guest(w_write, fd, msg + 4, 1, 0);
    call_guest(w_write, fd, player, 1, 0);
    call_guest(w_write, fd, U32(msg + 0x0C), U32(g_netmsg_sizes + 4 * type), 0);
    stack_free(4);
}

/* Read a message from the recording `fd`. Returns its time. */
uint32_t netmsg_read(gptr msg, uint32_t fd) {
    ICOUNT(55);
    call_guest(w_tell, fd, 0, 0, 0);
    call_guest(w_read, fd, msg + MSG_TIME, 4, 0);
    call_guest(w_read, fd, msg + MSG_TYPE, 1, 0);
    call_guest(w_read, fd, msg + MSG_PLAYER, 1, 0);
    netmsg_free(msg);
    uint32_t size = U32(g_netmsg_sizes + 4 * U8(msg + MSG_TYPE));
    U32(msg + MSG_DATA) = mem_alloc(size);
    U8(msg) |= 1;
    if ((int32_t)call_guest(w_read, fd, U32(msg + MSG_DATA), size, 0) <= 0 && size) fatal_error(0x806E3 /* "" */, 0x25E, 0x806DB /* "com.cpp" */);
    return U32(msg + MSG_TIME);
}

/* A recorder: its mode (byte: 1 to a file, 2 to the other machine), its file (-1 = none). */
#define RECORDER_FILE 0x04

/* Release a network message's attached buffer (flag bit 0 says it owns one). */
gptr netmsg_free(gptr m) {
    ICOUNT(14);
    if ((U8(m) & 1) && U32(m + 0xC)) mem_free(U32(m + 0xC));
    U32(m + 0xC) = 0;
    U8(m) &= 0xFE;
    return m;
}

/* Show `text` in the message box for `seconds` (0: long enough to read it). */
void message_show(gptr text, uint32_t seconds) {
    ICOUNT(13);
    if (!text) {
        U32(g_message_duration) = 0;
        return;
    }
    int32_t len = (int32_t)strlen(gstr(text));
    ICOUNT(16 + 5 * len + (seconds ? 0 : 12 + len));
    if (!seconds) seconds = (uint32_t)len / 14 + 6;
    gstrcpy(g_message_box, text);
    U32(g_message_start) = get_ticks();
    U32(g_message_duration) = seconds * 100;
    U8(g_message_hidden) = 0;
}

static gptr sprintf_message(gptr format, uint32_t a, uint32_t b) {
    call_guest_cdecl(w_sprintf, 4, g_message_buffer, format, a, b);
    return g_message_buffer;
}

/* Network game: name exchange. For the local player, copy the packet's state into `msg` and
   point it at our name; otherwise announce the opponent's name. */
void netmsg_set_names(gptr msg, uint32_t player) {
    ICOUNT(16);
    if (!U8(g_net_mode)) return;
    gptr packet = U32(g_net_packet);
    if (player == U32(g_local_player)) {
        gmemcpy(msg, packet + 0x2A, 0x14);
        U32(msg + 0x14) = packet;
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x807DA /* "Set name to %s" */, packet);
        U32(msg + 0x18) = packet + 0x10;
        U8(msg + 0x1C) = 1;
        U8(msg + 0x1D) = (uint8_t)player;
    } else if (U8(g_net_mode) == 1) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x807E9 /* "Set opponents name to %s" */, packet + 0x10);
        U32(msg + 0x14) = packet + 0x10;
    }
    U8(msg + 3) = 0;
    U8(msg + 2) = 0;
}

/* Copy `msg` back into the network packet, with its position value (clamped to 0..65535). */
void netmsg_store(gptr msg) {
    ICOUNT(82);
    if (!U8(msg + 0x1C)) return;
    if (U8(g_net_mode) == 2) U8(msg + 4) = 0;
    gptr packet = U32(g_net_packet);
    int32_t v = (int32_t)(U8(msg) * 6u + U16(msg + 0xA)) - U16(msg + 0xC) / 2;
    if (v > 0xFFFF) v = 0xFFFF;
    if (v < 0) v = 0;
    U32(msg + 0x20) = (uint32_t)v;
    U16(packet + 0x22) = (uint16_t)v;
    gmemcpy(packet + 0x2A, msg, 0x14);
}

/* Mark a network message slot as unused. */
void netmsg_slot_clear(gptr m) { ICOUNT(2); U32(m + 4) = 0xFFFFFFFF; }

/* Count an event for the local side (byte +2, and +0 in a host game, capped at 250). */
void netmsg_count_local(gptr msg) {
    ICOUNT(13);
    if (U8(msg + 2) < 250) U8(msg + 2)++;
    if (U8(g_net_mode) != 1) return;
    ICOUNT(8);
    if (U8(msg) < 250) U8(msg)++;
    netmsg_store(msg);
}

/* The same for the remote side (bytes +3 and +1). */
void netmsg_count_remote(gptr msg) {
    ICOUNT(13);
    if (U8(msg + 3) < 250) U8(msg + 3)++;
    if (U8(g_net_mode) != 1) return;
    ICOUNT(8);
    if (U8(msg + 1) < 250) U8(msg + 1)++;
    netmsg_store(msg);
}

/* Fill a sync message with the network frame number and both robots' positions, speeds and
   current move. */
void netmsg_snapshot_players(gptr m) {
    ICOUNT(37);
    U32(m) = U32(g_net_frame);
    for (uint32_t p = 0; p < 2; p++) {
        gptr har = U32(g_player1 + 4 * p);
        U32(m + 0x2C + 4 * p) = 0;
        U32(m + 0x0C + 8 * p) = U32(har + 0xA8);      /* x, y */
        U32(m + 0x10 + 8 * p) = U32(har + 0xAC);
        U32(m + 0x1C + 8 * p) = U32(har + 0xB4);      /* speed y, x */
        U32(m + 0x20 + 8 * p) = U32(har + 0xB0);
        U32(m + 0x34 + 4 * p) = U8(har + 0x4C);       /* move */
        U32(m + 0x04 + 4 * p) = U32(har + 0x98);      /* frame */
    }
}

/* Queue a message for sending (host game only): type, sender, then its payload. More than
   500 bytes waiting is fatal. */
void netmsg_queue_send(gptr msg) {
    ICOUNT(18);
    if (U8(g_net_mode) != 1) return;
    ICOUNT(40);
    uint32_t type = U8(msg + 4), n = U32(g_net_out_len);
    U8(g_net_out + n) = (uint8_t)type;
    U8(g_net_out + n + 1) = U8(g_local_player);
    U32(g_net_out_sent)++;
    gmemcpy(g_net_out + n + 2, U32(msg + 0x0C), U32(g_netmsg_sizes + 4 * type));
    U32(g_net_out_len) = n + 2 + U32(g_netmsg_sizes + 4 * type);
    U32(g_net_out_count)++;
    if ((int32_t)U32(g_net_out_len) > 500) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80230 /* "TOO MANY PACKETS WAITING\n %i packets waiting." */,
                         U32(g_net_out_count));
        fatal_error(g_message_buffer, 0x434, 0x8025E /* "com.cpp" */);
    }
}

/* Send both robots' remaining health (percent, 0..100) in the first pending sync message. */
void net_send_health(void) {
    uint32_t i = 0;
    while (!U8(g_net_sync + i * 0x24 + 0x1C) && i < 2) i++;
    ICOUNT(19 + 9 * i);
    if (i > 1) return;
    ICOUNT(54);
    for (uint32_t side = 0; side < 2; side++) {
        gptr p = U32(g_pilot1 + 4 * (i ^ side));
        int32_t pct = I16(p + 0x108) * 100 / I16(p + 0x10A);      /* health, its maximum */
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        U8(g_net_sync + i * 0x24 + 7 + side) = (uint8_t)pct;
    }
    netmsg_store(g_net_sync + i * 0x24);
}

/* Add a message (type, local player, payload) to the outgoing network buffer; more than 500
   bytes waiting is fatal. */
static void net_out_append(uint8_t type, gptr data) {
    ICOUNT(48);
    uint32_t len = U32(g_net_out_len);
    U8(g_net_out + len) = type;
    U32(g_net_out_sent)++;
    U8(g_net_out + len + 1) = U8(g_local_player);
    len += 2;
    U32(g_net_out_len) = len;
    gmemcpy(g_net_out + len, data, U32(g_netmsg_sizes + 4 * type));
    U32(g_net_out_count)++;
    U32(g_net_out_len) = len + U32(g_netmsg_sizes + 4 * type);
    if ((int32_t)U32(g_net_out_len) > 500) {
        call_guest_cdecl(w_sprintf, 3, g_message_buffer, 0x80230 /* "TOO MANY PACKETS WAITING\n %i packets waiting." */,
                         U32(g_net_out_count));
        fatal_error(g_message_buffer, 0x434, 0x8025E /* "com.cpp" */);
    }
}

/* Record a message (unless playing back): recorder mode 1 writes it to the recorder's file
   (+4, unless -1, networked or replaying), mode 2 queues it in a network game. */
void net_record_message(gptr recorder, gptr msg) {
    ICOUNT(18);
    if (U8(g_playing)) return;
    if (U8(recorder) == 1 && U32(recorder + 4) != 0xFFFFFFFF && U8(g_net_mode) != 1) {
        if (U8(g_replay_flags) & 2) return;
        U32(msg + 8) = U32(g_net_frame);
        netmsg_record(msg, U32(recorder + 4));
    }
    if (U8(recorder) == 2 && U8(g_net_mode) == 1) net_out_append(U8(msg + 4), U32(msg + 0x0C));
}

/* Send a game event (message type 10: a player byte and a dword): queue it in a network game,
   and record it when recording (net_record_message). */
void net_send_event(uint32_t player, uint32_t value) {
    /* Header (0x10 bytes), then the payload. It sits where the original keeps it, below its five
       saved registers, because the payload's padding bytes are sent uninitialised. */
    gptr msg = stack_alloc(0x18 + 20);
    ICOUNT(60);
    netmsg_init(msg);
    U8(msg + 0x10) = (uint8_t)player;
    U32(msg + 0x14) = value;
    U8(msg + 4) = 10;
    netmsg_free(msg);
    uint8_t type = U8(msg + 4);
    if (type == 0x0D) {
        U32(msg + 0x0C) = g_net_out;
    } else {
        U32(msg + 0x0C) = mem_alloc(U32(g_netmsg_sizes + 4 * type));
        U8(msg) |= 1;
        gmemcpy(U32(msg + 0x0C), msg + 0x10, U32(g_netmsg_sizes + 4 * type));
    }
    if (U8(g_net_mode) == 1) net_out_append(type, U32(msg + 0x0C));
    if (U8(g_recording)) net_record_message(g_record_mode, msg);
    netmsg_free(msg);
    stack_free(0x18 + 20);
}

/* Report an event of `type` (2 = a player's input, 0x12 = arena checksum, ...) concerning
   `player`: send it in a network game and store it when recording. */
void event_send(uint32_t type, uint32_t player, gptr data) {
    gptr m = stack_alloc(0x10);
    ICOUNT(21);
    netmsg_init(m);
    if (!U8(g_net_wait_ready) || (uint8_t)type != 0x0E) {
        U8(m + 4) = (uint8_t)type;
        U8(m + 5) = (uint8_t)player;
        U32(m + 0x0C) = data;
        if (U8(g_net_mode)) net_record_message(g_net_recorder, m);
        if (U8(g_recording)) net_record_message(g_record_mode, m);
    }
    netmsg_free(m);
    stack_free(0x10);
}

/* ---- doing what a message says --------------------------------------------------------------- */

/* The checksum of an arena or a robot in the message differs from ours: say which file isn't the same. If ours is what the
   game was made with, it must be the other one that was changed. */
static void check_file(uint32_t own, uint32_t theirs, gptr original, gptr name) {
    enum { OURS_CHANGED = 0xAE, THEIRS_CHANGED = 0xAF };
    if (own == theirs) return;
    ICOUNT(45);
    call_guest_cdecl(w_sprintf, 3, g_message_buffer, lang_string(own == U32(original) ? THEIRS_CHANGED : OURS_CHANGED), U32(name));
    message_show(g_message_buffer, 0);
    U8(g_net_lost) = 1;
}

static void check_checksum(gptr data) {
    enum { FIRST = 1, SECOND = 2, ARENA = 3, OTHER = 4 };
    U32(g_netmsg_checksum) = data;
    uint32_t kind = U8(data + 4), theirs = U32(data);
    ICOUNT(30);
    if (kind == OTHER) {
        if (U8(g_netmsg_player) != U32(g_local_player)) {
            U32(g_net_other_checksum) = theirs;
        } else if (theirs != U32(g_net_other_checksum) && U8(g_net_host)) {
            sprintf_message(0x803C7 /* "Check misc set fail:..." */, theirs, U32(g_net_other_checksum));
            fatal_message(0x97 /* "OUT OF SYNC ERROR" */, 0x1AD, 0x803F7 /* "com.cpp" */);
        }
    }
    if (kind == ARENA) {
        uint32_t arena = arena_base();
        check_file(U32(U32(g_buttons)), theirs, g_arena_checksums + 4 * arena, g_arena_files + 4 * arena);
    }
    if (kind == FIRST || kind == SECOND) {
        gptr har = U32(kind == FIRST ? g_player1 : g_player2);
        uint32_t model = (uint32_t)(int32_t)I16(har + HAR_MODEL);
        check_file(U32(har), theirs, g_robot_checksums + 4 * model, g_robot_files + 4 * model);
    }
}

/* What both robots do, as netmsg_snapshot_players notes it: position and speed of both, their moves and ticks. */
static const struct { uint32_t field; gptr text; } snapshot_checks[] = {
    {0x00, 0x803FF /* "Main counter is wrong!\n" */}, {0x0C, 0x80417 /* "Player 1 x coordinate wrong!\n" */},
    {0x10, 0x80435 /* .. y */}, {0x1C, 0x80453 /* .. xi */}, {0x20, 0x80472 /* .. yi */}, {0x04, 0x80491 /* "Player 1 count wrong!\n" */},
    {0x14, 0x804A8 /* "Player 2 x coordinate wrong!\n" */}, {0x18, 0x804C6}, {0x24, 0x804E4}, {0x28, 0x80503}, {0x08, 0x80522},
};

static void describe_snapshot(gptr format, gptr snapshot) {
    static const uint8_t numbers[8] = {0x0C, 0x10, 0x1C, 0x20, 0x14, 0x18, 0x24, 0x28};
    uint32_t v[16];
    ICOUNT(95);
    for (int i = 7; i >= 0; i--) {
        uint64_t bits = dbl_bits(dbl_from_flt(flt_from_dbl(dbl_mul(dbl_from_int(I32(snapshot + numbers[i])), 1 / 256.0))));
        v[2 * i] = (uint32_t)bits;
        v[2 * i + 1] = (uint32_t)(bits >> 32);
    }
    call_guest_cdecl(w_sprintf, 22, g_text_buffer, format, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11], v[12], v[13],
                     v[14], v[15], U32(snapshot + 0x34), U32(snapshot + 0x04), U32(snapshot + 0x38), U32(snapshot + 0x08));
    gstrcat(g_message_buffer, g_text_buffer);
}

/* Compare what the robots do here with what the other machine has said, and end the game with a long message, once F1 is
   pressed, if something differs. */
static void check_snapshot(gptr own) {
    enum { SIZE = 0x3C, FIRST_FRAMES = 5, F1 = 0x3B00 };
    const gptr other = g_net_snapshot;
    if (U8(g_netmsg_player) != U32(g_local_player)) {
        gmemcpy(other, own, SIZE);
        return;
    }
    ICOUNT(70);
    U32(g_netmsg_snapshot) = own;
    if (U32(own) < FIRST_FRAMES) return;
    bool wrong = false;
    for (uint32_t i = 0; i < sizeof snapshot_checks / sizeof *snapshot_checks; i++) {
        uint32_t field = snapshot_checks[i].field;
        if (U32(own + field) == U32(other + field)) continue;
        gstrcpy(g_message_buffer, snapshot_checks[i].text);
        wrong = true;
    }
    if (!wrong) return;
    call_guest_cdecl(w_sprintf, 4, g_text_buffer, 0x80539 /* "Main counter is %i and should be %i!\n" */, U32(own), U32(other));
    gstrcat(g_message_buffer, g_text_buffer);
    describe_snapshot(0x8055F /* "This machine reports:..." */, own);
    describe_snapshot(0x80614 /* "Other machine reports:..." */, other);
    while (bios_keybrd(0) != F1) IRQ_POLL();
    fatal_error(g_message_buffer, 0x4B8, 0x806CA /* "com.cpp" */);
}

/* An event: see net_send_event. */
static void do_event(gptr msg, gptr data) {
    enum { LEFT = 1, CHOICE_2 = 2, CHOICE = 3, RANDOM = 4 };
    U32(g_netmsg_event) = data;
    ICOUNT(20);
    switch (U8(data)) {
    case LEFT:
        U8(g_net_other_left) = 1;
        if (U8(msg + MSG_PLAYER) != U32(g_local_player) && U8(g_net_mode) == 1) {
            net_lib_send_text(lang_string(0xB2));
            net_count_left();
        }
        fatal_error(0x806DA /* "" */, 0x203, 0x806D2 /* "com.cpp" */);
        break;
    case CHOICE: U8(g_net_choice) = U8(data + 4); break;
    case RANDOM: U32(g_rand_seed_count) = U32(data + 4); break;
    case CHOICE_2: U8(g_net_choice2) = U8(data + 4); break;
    }
}

/* Do what a message from a recording or from the other machine says. */
void netmsg_process(gptr msg) {
    ICOUNT(85);
    if (U8(g_recording) && U8(g_net_mode) == 1) {
        U32(msg + MSG_TIME) = U32(g_net_frame);
        netmsg_record(msg, U32(g_record_fd));
    }
    for (U32(g_netmsg_index) = 0; I32(g_netmsg_index) < 2; U32(g_netmsg_index)++) {
        gptr har = U32(g_player1 + 4 * U32(g_netmsg_index));
        if (har && U8(har + HAR_PLAYER) == U8(msg + MSG_PLAYER)) U8(g_netmsg_player) = U8(g_netmsg_index);
    }
    gptr data = U32(msg + MSG_DATA);
    uint32_t player = U8(g_netmsg_player);
    switch (U8(msg + MSG_TYPE)) {
    case MSG_KEY:
        if (U8(msg + MSG_PLAYER) > U8(U32(g_controls) + 8)) break;
        ICOUNT(20);
        call_guest_cdecl(w_sprintf, 5, g_message_buffer, 0x80394 /* "Setting input..." */, U32(g_net_frame), player, U16(data));
        U32(U32(g_controls) + 4) = U16(data);
        U8(U32(g_controls) + 8) = U8(msg + MSG_PLAYER);
        break;
    case MSG_SHAREWARE: U8(g_melee_extra) = 0; break;
    case MSG_OPTIONS:
        ICOUNT(35);
        U32(g_netmsg_options) = data;
        recording_restore_options(data);
        if (U8(g_netmsg_player) != U32(g_local_player)) message_show(lang_string(0xB9), 0);
        break;
    case MSG_CHECKSUM: check_checksum(data); break;
    case MSG_WAITS:
        if (U8(msg + MSG_PLAYER) != U32(g_local_player)) U8(g_net_wait_ready) = 1;
        break;
    case MSG_READY: U8(g_net_wait_reply) = U8(g_net_wait_ready) = 0; break;
    case MSG_FRAME: U8(g_net_frame_done) = 1; break;
    case MSG_COLOR_NUMBERS:
        ICOUNT(18);
        gmemcpy(U32(g_pilot1 + 4 * player) + PILOT_COLORS, data, 3);
        pilot_apply_colors(U32(g_pilot1 + 4 * player), player);
        break;
    case MSG_COLORS:
        ICOUNT(14);
        gmemcpy(U32(g_pilot1 + 4 * player) + PILOT_PHOTO + 4, data, 0x90);
        break;
    case MSG_INPUT: har_queue_input(U32(g_player1 + 4 * player), U32(data)); break;
    case MSG_ROBOTS: check_snapshot(data); break;
    case MSG_EVENT: do_event(msg, data); break;
    }
}

/* Do what a recording says up to now. The message that is next is kept in g_recorded_msg. */
void recording_play(gptr recorder) {
    enum { FILE_MODE = 1 };
    ICOUNT(13);
    if (!(U8(g_recorded_msg_made) & 1)) {
        ICOUNT(7);
        U8(g_recorded_msg_made) |= 1;
        netmsg_init(g_recorded_msg);
        call_guest(w_register_destructor, 0x81980, 0, 0, 0);
    }
    if (U8(recorder) != FILE_MODE || U32(recorder + RECORDER_FILE) == 0xFFFFFFFF) return;
    for (;;) {
        ICOUNT(14);
        if (!U32(g_recorded_msg_time)) U32(g_recorded_msg_time) = netmsg_read(g_recorded_msg, U32(recorder + RECORDER_FILE));
        if (U32(g_recorded_msg_time) > U32(g_net_frame)) return;
        netmsg_process(g_recorded_msg);
        U32(g_recorded_msg_time) = 0;
    }
}

/* Do what the messages in `packet` say, `bytes` long together: for each its type, the player it is about, and its data. The
   packet itself is a message with them as data. */
void net_process_messages(gptr packet, int32_t bytes) {
    enum { MOST = 100 };
    gptr msg = stack_alloc(0x10);
    ICOUNT(35);
    netmsg_init(msg);
    U8(msg + MSG_PLAYER) = U8(packet + MSG_PLAYER);
    uint32_t count = 0;
    for (int32_t at = 0; at < bytes; count++) {
        ICOUNT(45);
        U8(msg + MSG_TYPE) = U8(U32(packet + MSG_DATA) + (uint32_t)at);
        U8(msg + MSG_PLAYER) = U8(U32(packet + MSG_DATA) + (uint32_t)at + 1);
        at += 2;
        U32(msg + MSG_DATA) = U32(packet + MSG_DATA) + (uint32_t)at;
        at += I32(g_netmsg_sizes + 4 * U8(msg + MSG_TYPE));
        netmsg_process(msg);
        if (at > MOST) {
            call_guest_cdecl(w_sprintf, 7, g_message_buffer, 0x80304 /* "ERROR in process_multiple_packets.." */, count, U32(g_net_packets_done),
                             U8(msg + MSG_TYPE), U32(g_net_last_bytes), (uint32_t)bytes);
            fatal_error(g_message_buffer, 0x142, 0x8038C /* "com.cpp" */);
        }
    }
    U32(g_net_last_bytes) = (uint32_t)bytes;
    U32(g_net_packets_done)++;
    netmsg_free(msg);
    stack_free(0x10);
}

/* Do what both machines have sent for this frame, the other one's first. */
void net_process_packets(void) {
    gptr packet = stack_alloc(0x10);
    ICOUNT(29);
    netmsg_init(packet);
    U32(packet + MSG_DATA) = g_net_out;
    net_process_messages(packet, I32(g_net_out_len));
    U32(packet + MSG_DATA) = g_net_own;
    net_process_messages(packet, I32(g_net_own_len));
    U32(g_net_out_len) = 0;
    U8(g_net_unused_flag) = 0;
    U32(g_net_own_len) = 0;
    netmsg_free(packet);
    stack_free(0x10);
}

/* Someone has left in the middle of the match. For the one who stays that counts as a win, for the other one as a defeat,
   but only once the loser has lost health. The numbers go to the arena. */
enum { SYNC_SIZE = 0x24, SYNC_WON = 0, SYNC_LOST = 1, SYNC_HEALTH = 7 /* uint8, in percent */, SYNC_PLAYER = 0x1D, FULL_HEALTH = 100 };
static uint32_t own_side(void) { return U8(g_net_sync + SYNC_PLAYER) != U32(g_local_player); }

void net_count_left(void) {
    uint32_t side = own_side();
    gptr own = g_net_sync + side * SYNC_SIZE, other = g_net_sync + (side ^ 1) * SYNC_SIZE;
    ICOUNT(5);
    if (U8(g_pause_allowed) && U8(other + SYNC_HEALTH) < FULL_HEALTH) U8(own + SYNC_WON)++;
    netmsg_store(own);
}

void net_count_quit(void) {
    gptr own = g_net_sync + own_side() * SYNC_SIZE;
    ICOUNT(5);
    if (U8(g_pause_allowed) && U8(own + SYNC_HEALTH) < FULL_HEALTH) U8(own + SYNC_LOST)++;
    netmsg_store(own);
}

/* ---- the connection -------------------------------------------------------------------------- */

/* A connection is only made if the program that starts the game for a network or modem has added its own argument to the
   command line. */
void net_start(void) {
    enum { VERSION = 100 };
    ICOUNT(22);
    int32_t players = net_lib_start(VERSION, I32(g_argc), U32(g_argv), g_local_player);
    if (players <= 0) return;
    ICOUNT(35);
    uint32_t number = U32(g_local_player), other = 3 - number;
    U32(g_local_player) = number - 1;
    U32(g_net_opponent) = other - 1;
    if (!U32(g_local_player)) U8(g_net_host) = 1;
    call_guest_cdecl(w_sprintf, 5, g_message_buffer, 0x806E4 /* "Net number %i, Opponents net number %i, players %i" */, U32(g_local_player),
                     U32(g_net_opponent), players);
    if (players > 1) net_lib_wait(U32(g_net_opponent) + 1);
    U8(g_net_mode) = 1;
    U8(g_net_started) = 1;
    if (players == 1) {
        U8(g_net_mode) = 2;
        U8(g_net_host) = 0;
    }
}

/* Tell the other machine that this one quits. */
void net_leave(void) {
    ICOUNT(9);
    if (U8(g_net_left)) return;
    U8(g_net_left) = 1;
    if (U8(g_net_mode) && !U8(g_net_other_left)) {
        net_send_event(1, 0);
        net_count_quit();
        net_end_frame();
    }
    U8(g_net_mode) = 0;
}

/* Send this frame's messages to the other machine and wait for its own; longer while either of them loads something.
   Then g_net_out holds the other's messages, and g_net_own this one's from the same frame, some frames ago (the lag). */
static void net_exchange_packets(void) {
    enum { PACKET_LENGTH = 2, PACKET_DATA = 10, LOADING = 2 /* ARENA_FLAGS */, LOADS = 8 /* HAR_PUSHED */ };
    gptr packet = U32(g_net_packet_out);
    ICOUNT(110);
    U16(packet + PACKET_LENGTH) = U16(g_net_out_len);
    U32(g_net_packets)++;
    gmemcpy(packet + PACKET_DATA, g_net_out, U16(g_net_out_len));
    bool slow = !U8(g_net_answered) || (U32(g_buttons) && U8(U32(g_buttons) + ARENA_FLAGS) & LOADING)
             || (U32(g_player1) && U8(U32(g_player1) + HAR_PUSHED) & LOADS) || (U32(g_player2) && U8(U32(g_player2) + HAR_PUSHED) & LOADS);
    gptr own = net_lib_exchange(I32(g_net_opponent) + 1, slow ? 60 : 10, slow ? 1200 : 600);
    if (!own) fatal_error(lang_string(0x96) /* "Other player stopped responding!" */, 0x3D5, 0x8071F /* "com.cpp" */);
    gptr other = U32(g_net_packet_in);
    gmemcpy(g_net_out, other + PACKET_DATA, U16(other + PACKET_LENGTH));
    U32(g_net_out_len) = U16(other + PACKET_LENGTH);
    gmemcpy(g_net_own, own + PACKET_DATA, U16(own + PACKET_LENGTH));
    U8(g_net_answered) = 1;
    U32(g_net_own_len) = U16(own + PACKET_LENGTH);
    U32(g_net_answers)++;
}

/* The texts that other players have written, 20 at a time: from whom, what for, whether they have been shown, and the text. */
static void show_texts(void) {
    enum { SLOTS = 20, SIZE = 0x50, KIND = 0x10, SHOWN = 0x11, TEXT = 0x14 };
    enum { SAID = 1, SAID_TO_ALL = 2, DID = 5 };
    for (uint32_t i = 0; i < SLOTS; i++) {
        gptr slot = U32(g_net_texts) + i * SIZE;
        ICOUNT(10);
        if (U8(slot + SHOWN)) continue;
        uint32_t kind = U8(slot + KIND);
        ICOUNT(10);
        if (kind == SAID || kind == SAID_TO_ALL || (kind == DID && U8(g_net_mode) == 2))
            message_show(sprintf_message(kind == DID ? 0x80737 /* "%s %s\n" */ : 0x80727 /* "%s: %s\n" */, slot, slot + TEXT), 0);
        U8(U32(g_net_texts) + i * SIZE + SHOWN) = 1;
    }
}

/* Get the messages for this frame: from the recording that is played, or from the other machine. */
void net_receive(void) {
    enum { PAUSED = 2 };
    ICOUNT(20);
    if (U8(g_playing)) {
        if (!(U8(g_replay_flags) & PAUSED)) recording_play(g_record_mode);
        return;
    }
    if (U8(g_net_mode)) net_lib_poll();
    if (U8(g_net_mode) == 1) net_exchange_packets();
    show_texts();
}

/* ---- keeping both sides in step ------------------------------------------------------------- */

/* Tell the other side that this frame is over and process what has come in. A connection that
   just ended releases the controls. Always returns 0. */
uint8_t net_end_frame(void) {
    gptr msg = stack_alloc(0x10 + 12);
    ICOUNT(45);
    netmsg_init(msg);
    U32(g_net_last_frame) = U32(g_net_frame);
    U8(msg + 4) = 11;
    netmsg_queue_send(msg);
    U32(g_net_frames)++;
    call_guest(w_srand, U32(g_net_frame), U32(g_net_frames), EBX, ECX);
    net_receive();
    if (U8(g_net_mode) == 1 && !U8(g_net_unused)) {
        if (U32(g_player1)) U8(U32(g_player1) + 0x8E0) = 0;
        if (U32(g_player2)) U8(U32(g_player2) + 0x8E0) = 0;
        U32(U32(g_controls) + 4) = 0;
        U8(U32(g_controls) + 8) = 0xFF;
        net_process_packets();
    }
    U8(g_net_frame_done) = 0;
    netmsg_free(msg);
    stack_free(0x10 + 12);
    return 0;
}

/* End as many frames as the connection lags behind, plus one. */
void net_flush_frames(void) {
    ICOUNT(8);
    for (int32_t i = 0; i < I32(g_net_lag) + 1; i++) ICOUNT(6), net_end_frame();
}

/* Keep reading input until the byte at `flag` is cleared or the connection ends. */
static void net_wait(uint32_t flag) {
    while (U8(flag) && U8(g_net_mode) == 1) {
        menu_input_read(U32(g_controls), 0xFF);
        IRQ_POLL_AT(0x2F122u);
    }
}

/* In a network game, wait with a message on the screen until the other side is ready. */
void net_wait_ready(void) {
    ICOUNT(11);
    if (U8(g_net_mode) != 1) return;
    U8(g_net_wait_ready) = 1;
    net_end_frame();
    net_wait_box(lang_string(0xAD), 0x50, 0x41, 0xF0, 0x87);
    net_wait(g_net_wait_ready);
}

/* Announce event 17 and wait until the other side has answered it. */
void net_wait_reply(void) {
    ICOUNT(16);
    if (U8(g_net_mode) != 1) return;
    event_send(0x11, U8(g_local_player), 0);
    net_wait(g_net_wait_reply);
}

/* ---- recordings of fights ------------------------------------------------------------------- */

/* The game's command line can record fights ("REC") and play them back ("PLAY" and a name). A recording
   holds both pilots with their photos, the points, the settings that matter in a fight, and then the
   messages with what the players did (netmsg_record). */
/* The settings, as they are saved: eight numbers, then bits of the options. */
enum { SAVED_OPTIONS = 0x10, SAVED_SIZE = 0x14, ARENA_BIT = 4 };
static const uint32_t saved_numbers[8] = {g_throw_range, g_hit_pause, g_block_damage, g_vitality, g_jump_height, g_player1_input, g_player2_input, g_player2_input_kept};
static const struct { uint32_t options; uint8_t bit, count, saved_bit; } saved_bits[] = {
    {g_options_hi, 0, 4, 0}, {g_options_hi, 5, 10, 9}, {g_options, 4, 1, 19}, {g_options2, 1, 4, 20}, {g_options, 5, 1, 24},
};
#define SAVED_BITS (sizeof saved_bits / sizeof *saved_bits)

/* Save them; the last seven bits stay as they are. */
void net_options_write(gptr saved) {
    ICOUNT(130);
    for (uint32_t i = 0; i < 8; i++) U16(saved + 2 * i) = U16(saved_numbers[i]);
    uint32_t v = (U32(saved + SAVED_OPTIONS) & 0xFE000000) | (U8(g_arena) & 0x1Fu) << ARENA_BIT;
    for (uint32_t i = 0; i < SAVED_BITS; i++)
        v |= (uint32_t)(U16(saved_bits[i].options) >> saved_bits[i].bit & ((1u << saved_bits[i].count) - 1)) << saved_bits[i].saved_bit;
    U32(saved + SAVED_OPTIONS) = v;
}

/* Take over the settings of a recording, or those of the host of a network game. */
void recording_restore_options(gptr saved) {
    ICOUNT(140);
    for (uint32_t i = 0; i < 8; i++) {
        bool input = saved_numbers[i] == g_player1_input || saved_numbers[i] == g_player2_input;
        if (!input || !U8(g_net_mode)) U16(saved_numbers[i]) = U16(saved + 2 * i);
    }
    uint32_t v = U32(saved + SAVED_OPTIONS);
    for (uint32_t i = 0; i < SAVED_BITS; i++) {
        uint32_t mask = (1u << saved_bits[i].count) - 1, bits = v >> saved_bits[i].saved_bit & mask;
        U16(saved_bits[i].options) = (uint16_t)((U16(saved_bits[i].options) & ~(mask << saved_bits[i].bit)) | bits << saved_bits[i].bit);
    }
    U8(g_arena) = v >> ARENA_BIT & 0x1F;
}

#define PHOTO 0x114                                     /* of a pilot, see photo_slot_write */
static void record_fighter(gptr pilot, uint32_t fd) {
    robot_save(pilot, fd);
    photo_slot_write(pilot + PHOTO, (int32_t)fd);
}

static void replay_fighter(gptr pilot, uint32_t fd) {
    robot_load(pilot, fd);
    photo_slot_read(pilot + PHOTO, (int32_t)fd);
}

/* What follows the pilots in a recording, one after another. */
static const struct { uint32_t address, size; } recorded[] = {{g_points, 8}, {g_hidden_opponent, 1}, {g_arena_variation, 1}, {g_match_kind, 1}};

/* Start to play the recording `name`. In one of a network game both robots do what the messages say. */
void recording_open(gptr recorder, gptr name) {
    ICOUNT(65);
    uint32_t fd = call_guest_cdecl(w_sopen, 2, name, 0x200 /* binary, to read */);
    U32(recorder + RECORDER_FILE) = fd;
    if (fd == 0xFFFFFFFF) fatal_error(0x80285 /* "ERROR OPENING PLAY FILE" */, 0x51, 0x8027D /* "com.cpp" */);
    U8(recorder) = 1;
    U32(g_play_length) = call_guest(w_filelength, fd, 0, 0, 0);
    replay_fighter(U32(g_pilot1), fd);
    replay_fighter(U32(g_pilot2), fd);
    for (uint32_t i = 0; i < 4; i++) call_guest(w_read, fd, recorded[i].address, recorded[i].size, 0);
    gptr saved = stack_alloc(0x18);
    call_guest(w_read, fd, saved, SAVED_SIZE, 0);
    recording_restore_options(saved);
    gptr networked = saved + SAVED_SIZE;
    call_guest(w_read, fd, networked, 1, 0);
    if (U8(networked)) U16(g_player1_input) = U16(g_player2_input) = 9;
    stack_free(0x18);
}

/* Start to record a fight in the file `name`. */
void recording_create(gptr recorder, gptr name) {
    gptr saved = stack_alloc(0x18), networked = saved + SAVED_SIZE;
    ICOUNT(60);
    U8(networked) = U8(g_net_mode);
    uint32_t fd = call_guest_cdecl(w_sopen, 3, name, 0x221 /* binary, to write, new */, 0x180);
    U32(recorder + RECORDER_FILE) = fd;
    if (fd == 0xFFFFFFFF) fatal_error(0x802A5 /* "ERROR OPENING RECORD FILE" */, 0x6E, 0x8029D /* "com.cpp" */);
    U8(recorder) = 1;
    if (U8(networked) != 1) U8(networked) = 0;
    record_fighter(U32(g_pilot1), fd);
    record_fighter(U32(g_pilot2), fd);
    for (uint32_t i = 0; i < 4; i++) call_guest(w_write, fd, recorded[i].address, recorded[i].size, 0);
    U32(saved + SAVED_OPTIONS) = 0;                     /* the original leaves the last seven bits to chance */
    net_options_write(saved);
    call_guest(w_write, fd, saved, SAVED_SIZE, 0);
    call_guest(w_write, fd, networked, 1, 0);
    stack_free(0x18);
}

/* Copy a file. */
void file_copy(gptr from, gptr to) {
    enum { CHUNK = 1200 };
    ICOUNT(33);
    int32_t in = (int32_t)call_guest_cdecl(w_sopen, 2, from, 0x200 /* binary, to read */);
    int32_t out = (int32_t)call_guest_cdecl(w_sopen, 3, to, 0x261 /* binary, to write, emptied */, 0x180);
    if (in >= 0 && out >= 0) {
        int32_t left = (int32_t)call_guest(w_filelength, (uint32_t)in, 0, 0, 0), size = CHUNK;
        while (left) {
            ICOUNT(14);
            call_guest(w_read, (uint32_t)in, g_message_buffer, (uint32_t)size, 0);
            call_guest(w_write, (uint32_t)out, g_message_buffer, (uint32_t)size, 0);
            left -= size;
            if (left < size) size = left;
        }
    }
    /* The original leaves both open: after about seven recordings kept this way no file could be opened. */
    if (in >= 0) call_guest(w_close, (uint32_t)in, 0, 0, 0);
    if (out >= 0) call_guest(w_close, (uint32_t)out, 0, 0, 0);
}

/* End a recording, or playing one. With "SAVE_REC" on the command line the recording is kept under the
   first free name from OMF00000.REC on. */
void recording_close(gptr recorder) {
    gptr msg = stack_alloc(0x10);
    ICOUNT(45);
    netmsg_init(msg);
    U8(msg + 4) = 0;
    if (U32(recorder + RECORDER_FILE) != 0xFFFFFFFF) {
        U32(g_net_frame)++;
        net_record_message(g_record_mode, msg);
        call_guest(w_close, U32(recorder + RECORDER_FILE), 0, 0, 0);
    }
    if (U8(g_keep_recordings) && U32(recorder + RECORDER_FILE) != 0xFFFFFFFF) {
        for (uint32_t i = 0; i < 9999; i++) {
            ICOUNT(110);
            call_guest(w_ltoa, i, g_message_buffer, 10, 0);
            gstrcpy(g_text_buffer, 0x80266 /* "OMF00000" */);
            gstrcpy(g_text_buffer + 8 - (uint32_t)strlen(gstr(g_message_buffer)), g_message_buffer);
            strcat(gstr(g_text_buffer), ".REC");
            if (file_exists(g_text_buffer)) continue;
            file_copy(0x80274 /* "LAST.REC" */, g_text_buffer);
            break;
        }
    }
    U32(recorder + RECORDER_FILE) = 0xFFFFFFFF;
    netmsg_free(msg);
    stack_free(0x10);
}

/* The C++ destructor of a recorder. */
gptr recorder_exit(gptr recorder) {
    recording_close(recorder);
    return recorder;
}

/* The C++ constructor of the variables in this file; the C library calls it at the start. */
void com_construct(void) {
    ICOUNT(9);
    call_guest(w_register_static, 0x81964, 0, 0, 0);
    netmsg_init(g_com_msg);
    U32(g_com_constructed) = 1;
}
