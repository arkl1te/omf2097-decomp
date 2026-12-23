/* com.cpp - network/modem messages, rewritten from the recompiled code (in progress). */
#include "guest.h"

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
    strcpy(gstr(g_message_box), gstr(text));
    U32(g_message_start) = get_ticks();
    U32(g_message_duration) = seconds * 100;
    U8(g_message_hidden) = 0;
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

/* Reset a network message queue, stamping it with the current timer tick. */
gptr netmsg_queue_init(gptr q) {
    ICOUNT(245);
    U8(q) = 0;
    U8(q + 1) = 0;
    memset(mem + q + 2, 0, 0x138);
    U32(q + 0x144) = 0;
    U32(q + 0x140) = U16(g_timer_ticks);
    return q;
}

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
        call_guest(fatal_error, g_message_buffer, 0x434, 0x8025E /* "com.cpp" */, 0);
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

/* Leave a network screen: restore the timer tick saved at +0x140, the saved background (+0x144)
   and mark the whole screen to be redrawn. */
gptr net_screen_close(gptr s) {
    ICOUNT(958);
    U16(g_timer_ticks) = U16(s + 0x140);
    if (U32(s + 0x144)) call_guest(w_operator_delete, saved_rect_restore(U32(s + 0x144)), 0, 0, 0);
    U32(s + 0x144) = 0;
    memset(mem + g_dirty_cells, 1, 0x7D1);
    return s;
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
        call_guest(fatal_error, g_message_buffer, 0x434, 0x8025E /* "com.cpp" */, 0);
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
    if (!U8(0x905EC) || (uint8_t)type != 0x0E) {
        U8(m + 4) = (uint8_t)type;
        U8(m + 5) = (uint8_t)player;
        U32(m + 0x0C) = data;
        if (U8(g_net_mode)) net_record_message(0x843A4, m);
        if (U8(g_recording)) net_record_message(g_record_mode, m);
    }
    netmsg_free(m);
    stack_free(0x10);
}

/* ---- keeping both sides in step ------------------------------------------------------------- */

#define NET_WAIT_READY 0x905ECu         /* byte: cleared when the other side says it is there */
#define NET_WAIT_REPLY 0x905EDu         /* byte: the same for net_wait_reply */

/* Tell the other side that this frame is over and process what has come in. A connection that
   just ended releases the controls. Always returns 0. */
uint8_t net_end_frame(void) {
    gptr msg = stack_alloc(0x10 + 12);
    ICOUNT(45);
    netmsg_init(msg);
    U32(0x82F60) = U32(g_net_frame);
    U8(msg + 4) = 11;
    netmsg_queue_send(msg);
    U32(0x8357C)++;
    call_guest(f_06c243 /* srand */, U32(g_net_frame), U32(0x8357C), EBX, ECX);
    call_guest(f_02db18, EAX, EDX, EBX, ECX);
    if (U8(g_net_mode) == 1 && !U8(0x83580)) {
        if (U32(g_player1)) U8(U32(g_player1) + 0x8E0) = 0;
        if (U32(g_player2)) U8(U32(g_player2) + 0x8E0) = 0;
        U32(U32(g_controls) + 4) = 0;
        U8(U32(g_controls) + 8) = 0xFF;
        call_guest(f_02df38, EAX, EDX, EBX, ECX);
    }
    U8(0x83578) = 0;
    netmsg_free(msg);
    stack_free(0x10 + 12);
    return 0;
}

/* End as many frames as the connection lags behind, plus one. */
void net_flush_frames(void) {
    ICOUNT(8);
    for (int32_t i = 0; i < I32(0x82588) + 1; i++) ICOUNT(6), net_end_frame();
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
    U8(NET_WAIT_READY) = 1;
    net_end_frame();
    gptr text = lang_string(0xAD);
    PUSH32(0x87);                       /* the callee pops it */
    call_guest(f_02ef40, text, 0x50, 0x41, 0xF0);
    net_wait(NET_WAIT_READY);
}

/* Announce event 17 and wait until the other side has answered it. */
void net_wait_reply(void) {
    ICOUNT(16);
    if (U8(g_net_mode) != 1) return;
    event_send(0x11, U8(g_local_player), 0);
    net_wait(NET_WAIT_REPLY);
}

/* ---- recordings of fights ------------------------------------------------------------------- */

/* The game's command line can record fights ("REC") and play them back ("PLAY" and a name). A recording
   holds both pilots with their photos, the points, the settings that matter in a fight, and then the
   messages with what the players did (netmsg_record). A recorder: its mode (byte), its file (+4, -1 =
   none). */
#define RECORDER_FILE 0x04

/* The settings, as they are saved: eight numbers, then bits of the options. */
enum { SAVED_OPTIONS = 0x10, SAVED_SIZE = 0x14, ARENA_BIT = 4 };
static const uint32_t saved_numbers[8] = {0x8E5D6, g_hit_pause, 0x8E5DA, 0x8E5DC, 0x8E5DE, g_player1_input, g_player2_input, g_player2_input_kept};
static const struct { uint32_t options; uint8_t bit, count, saved_bit; } saved_bits[] = {
    {g_options_hi, 0, 4, 0}, {g_options_hi, 5, 10, 9}, {g_options, 4, 1, 19}, {g_options2, 1, 4, 20}, {g_options, 5, 1, 24},
};
#define SAVED_BITS (sizeof saved_bits / sizeof *saved_bits)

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

#define PHOTO 0x114                                     /* of a pilot, see part_slot_write */
static void record_fighter(gptr pilot, uint32_t fd) {
    robot_save(pilot, fd);
    part_slot_write(pilot + PHOTO, (int32_t)fd);
}

static void replay_fighter(gptr pilot, uint32_t fd) {
    robot_load(pilot, fd);
    part_slot_read(pilot + PHOTO, (int32_t)fd);
}

/* What follows the pilots in a recording, one after another. */
static const struct { uint32_t address, size; } recorded[] = {{g_points, 8}, {g_hidden_opponent, 1}, {g_arena_variation, 1}, {g_match_kind, 1}};

/* Start to play the recording `name`. In one of a network game both robots do what the messages say. */
void recording_open(gptr recorder, gptr name) {
    ICOUNT(65);
    uint32_t fd = call_guest_cdecl(w_sopen, 2, name, 0x200 /* binary, to read */);
    U32(recorder + RECORDER_FILE) = fd;
    if (fd == 0xFFFFFFFF) call_guest(fatal_error, 0x80285 /* "ERROR OPENING PLAY FILE" */, 0x51, 0x8027D /* "com.cpp" */, 0);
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
    ICOUNT(190);
    U8(networked) = U8(g_net_mode);
    uint32_t fd = call_guest_cdecl(w_sopen, 3, name, 0x221 /* binary, to write, new */, 0x180);
    U32(recorder + RECORDER_FILE) = fd;
    if (fd == 0xFFFFFFFF) call_guest(fatal_error, 0x802A5 /* "ERROR OPENING RECORD FILE" */, 0x6E, 0x8029D /* "com.cpp" */, 0);
    U8(recorder) = 1;
    if (U8(networked) != 1) U8(networked) = 0;
    record_fighter(U32(g_pilot1), fd);
    record_fighter(U32(g_pilot2), fd);
    for (uint32_t i = 0; i < 4; i++) call_guest(w_write, fd, recorded[i].address, recorded[i].size, 0);
    for (uint32_t i = 0; i < 8; i++) U16(saved + 2 * i) = U16(saved_numbers[i]);
    uint32_t v = (U8(g_arena) & 0x1Fu) << ARENA_BIT;     /* the original leaves the last seven bits to chance */
    for (uint32_t i = 0; i < SAVED_BITS; i++)
        v |= (uint32_t)(U16(saved_bits[i].options) >> saved_bits[i].bit & ((1u << saved_bits[i].count) - 1)) << saved_bits[i].saved_bit;
    U32(saved + SAVED_OPTIONS) = v;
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
