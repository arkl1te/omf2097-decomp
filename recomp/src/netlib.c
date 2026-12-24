/* The library for network games that Epic gave to its games of 1995. It talks to a driver, a program that has connected the
 * machines and started the game: NETIPX.EXE, NETMODEM.EXE or the Challenge Arena, NETARENA.EXE. Rewritten from the
 * recompiled code. In this build runtime/net.c stands in for the driver.
 *
 * Both machines exchange one packet per frame. Each has a number, and what a player does counts some frames later (the lag),
 * so that there is time for it to arrive. A packet that doesn't come is asked for again. */
#include "guest.h"

/* The driver's block of memory. Addresses in it are in the form segment:offset. */
#define BLOCK U32(g_net_block)
enum { B_VECTOR = 0x00 /* int16: the interrupt that calls the driver */, B_VERSION = 0x02 /* int16 */, B_PLAYER = 0x04 /* int16: this one, 1 or 2 */,
       B_PLAYERS = 0x06 /* int16 */, B_COMMAND = 0x08 /* int16 */, B_ARGUMENT = 0x0A /* int16 */, B_RESULT = 0x0C /* int16 */,
       B_LAG = 0x12 /* int16: in frames */, B_GONE = 0x34 /* int8 per player, from 1 on */, B_TEXT = 0x5C /* for the arena */,
       B_STATUS = 0x98 /* g_net_packet: names, points */, B_UNUSED = 0x9C, B_TEXTS = 0xA0, B_RECEIVED = 0xA4 /* a packet */,
       B_TO_SEND = 0x2F2 /* a packet */, B_NAME = 0x540 };
enum { POLL = 0, SEND = 1, RECEIVE = 2 };               /* commands */

/* A packet. Behind its data, and counted with it, is its number, or a number and RESEND to ask for that one again. */
enum { P_LENGTH = 0x02 /* uint16 */, P_DATA = 0x0A, PACKET_SIZE = 0x24E, MOST_DATA = 0x200, NOT_THERE = 0x7FFF /* as length */, RESEND = 0xFF };
enum { NUMBERS = 0x80, SLOTS = 16 };

#define RECEIVED(slot) (0x91F05u + (slot) * PACKET_SIZE)            /* the other player's packets, by their slot */
#define SENT(slot) (RECEIVED(SLOTS) + (slot) * PACKET_SIZE)         /* and this player's */

/* Let the driver do something for or with player `player` (from 1 on). */
int32_t net_driver_command(uint32_t player, uint32_t command) {
    enum { REGISTERS = 0x28 };
    ICOUNT(155);
    U16(BLOCK + B_COMMAND) = (uint16_t)command;
    U16(BLOCK + B_ARGUMENT) = (uint16_t)player;
    gptr registers = stack_alloc(REGISTERS);
    gmemset(registers, 0, REGISTERS);
    call_guest(w_intr, (uint32_t)(int32_t)I16(BLOCK + B_VECTOR), registers, 0, 0);
    stack_free(REGISTERS);
    return I16(BLOCK + B_RESULT);
}

/* Give the driver time to do its work. */
void net_lib_poll(void) { net_driver_command(0, POLL); }

/* Send the packet in g_net_packet_out. */
void net_send_packet(uint32_t player) { net_driver_command(player, SEND); }

/* Take a packet that has arrived into g_net_packet_in. Returns 0, or 1 if there is none. */
int32_t net_receive_packet(uint32_t player) { return net_driver_command(player, RECEIVE); }

int32_t net_has_left(uint32_t player) { ICOUNT(34); return I8(BLOCK + B_GONE + player); }

uint32_t net_hex_number(gptr text) {
    uint32_t value = 0;
    ICOUNT(33);
    if (!text) return 0;
    for (;; text++) {
        uint8_t c = U8(text);
        ICOUNT(26);
        if (c >= '0' && c <= '9') value = value << 4 | (uint32_t)(c - '0');
        else if (c >= 'A' && c <= 'F') value = value << 4 | (uint32_t)(c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') value = value << 4 | (uint32_t)(c - 'a' + 10);
        else return value;
    }
}

static gptr linear(uint32_t address) { return (address >> 16 << 4) + (address & 0xFFFF); }

/* Look for the driver: its argument on the command line is "!" and the address of its block in hexadecimal. Returns the
   number of players, 0 without a driver or -1 if it is of another version or for another library, and in `number` which
   one this is, from 1 on. */
int32_t net_lib_start(int32_t version, int32_t argc, gptr argv, gptr number) {
    ICOUNT(35);
    BLOCK = 0;
    for (int32_t i = 1; i < argc; i++) {
        gptr argument = U32(argv + 4 * (uint32_t)i);
        ICOUNT(17);
        if (U8(argument) != '!') continue;
        ICOUNT(100);
        BLOCK = linear(net_hex_number(argument + 1));
        if (I16(BLOCK + B_VERSION) < version) return -1;
        if (call_guest(w_stricmp, BLOCK + B_NAME, 0x81240 /* "Epic Challenge Arena, Copyright 1995 ..." */, 0, 0)) return -1;
        U32(g_net_packet) = linear(U32(BLOCK + B_STATUS));
        U32(g_net_unused_status) = linear(U32(BLOCK + B_UNUSED));
        U32(g_net_packet_in) = BLOCK + B_RECEIVED;
        U32(g_net_packet_out) = BLOCK + B_TO_SEND;
        U32(g_net_texts) = linear(U32(BLOCK + B_TEXTS));
        U32(number) = (uint32_t)(int32_t)I16(BLOCK + B_PLAYER);
        I32(g_net_lag) = I16(BLOCK + B_LAG);
        return I16(BLOCK + B_PLAYERS);
    }
    U32(number) = 1;
    return 0;
}

/* Tell the other players in the arena something about this one. */
void net_lib_send_text(gptr text) {
    ICOUNT(23 + 5 * (int32_t)strlen(gstr(text)));
    gstrcpy(BLOCK + B_TEXT, text);
}

/* The time in 1/55 seconds, from the BIOS' timer. It keeps rising at midnight, when that starts again. */
uint32_t net_time(void) {
    const gptr bios_ticks = 0x82594, days = 0x8258C /* 0x10000 ticks each, as in the high half */, last = 0x82590;
    ICOUNT(46);
    uint32_t now = U32(U32(bios_ticks)) + U32(days);
    if (now < U32(last)) {
        U16(days + 2)++;
        now += U32(days);
    }
    U32(last) = now;
    return now * 100 / 33;
}

/* Send the packet in g_net_packet_out as number `number`. One that is too long only makes a sound. */
void net_send_numbered(uint32_t player, uint8_t number) {
    enum { TONE = 500, TIME = 10 };
    gptr packet = U32(g_net_packet_out);
    ICOUNT(35);
    if (U16(packet + P_LENGTH) > MOST_DATA) {
        call_guest(w_sound, TONE, 0, 0, 0);
        call_guest(w_delay, TIME, 0, 0, 0);
        call_guest(w_nosound, 0, 0, 0, 0);
        return;
    }
    U8(packet + P_DATA + U16(packet + P_LENGTH)++) = number;
    net_send_packet(player);
    U16(packet + P_LENGTH)--;
}

/* How many packets after `from` number `to` is, -64 to 63, as the numbers start again after 127. */
int32_t net_numbers_after(uint8_t from, uint32_t to) {
    int32_t after = (int32_t)(to - from) & (NUMBERS - 1);
    ICOUNT(42);
    return after < NUMBERS / 2 ? after : after - NUMBERS;
}

/* Take the last byte off the packet that has arrived. */
static uint8_t last_byte(void) {
    gptr packet = U32(g_net_packet_in);
    U16(packet + P_LENGTH)--;
    return U8(packet + P_DATA + U16(packet + P_LENGTH));
}

/* Before the first frame: the packets of the frames that the lag skips are empty. */
static void start_exchange(void) {
    ICOUNT(20 + 16 * 16);
    U8(g_net_number) = (uint8_t)(U32(g_net_lag) + 0x44);
    U32(g_net_slot) = U32(g_net_lag) + 1;
    int32_t slot = 0;
    for (; slot < I32(g_net_slot); slot++) U16(RECEIVED((uint32_t)slot) + P_LENGTH) = 0, U16(SENT((uint32_t)slot) + P_LENGTH) = 0;
    for (; slot < SLOTS; slot++) U16(RECEIVED((uint32_t)slot) + P_LENGTH) = NOT_THERE, U16(SENT((uint32_t)slot) + P_LENGTH) = 0;
}

/* Do what the packet that has arrived is for: keep it, or send the one again that it asks for. `*sent` is the number of the
   packet that was sent last, which isn't sent again at once. */
static void packet_arrived(uint32_t player, uint8_t *sent) {
    gptr packet = U32(g_net_packet_in);
    ICOUNT(30);
    if (!U16(packet + P_LENGTH)) return;
    uint8_t number = last_byte();
    int32_t lag = I32(g_net_lag);
    if (number == RESEND) {
        ICOUNT(50);
        number = last_byte() & (NUMBERS - 1);
        int32_t after = net_numbers_after(U8(g_net_number), number);
        if (after < -(2 * lag + 1) || after > 0 || number == *sent) return;
        gmemcpy(U32(g_net_packet_out), SENT((U32(g_net_slot) + (uint32_t)after) & (SLOTS - 1)), PACKET_SIZE);
        net_send_numbered(player, number);
        *sent = number;
        return;
    }
    ICOUNT(40);
    int32_t after = net_numbers_after(U8(g_net_number), number & (NUMBERS - 1));
    if (after < -lag || after > lag + 1) return;
    gmemcpy(RECEIVED((U32(g_net_slot) + (uint32_t)after) & (SLOTS - 1)), packet, PACKET_SIZE);
}

/* Send this frame's packet, in g_net_packet_out, and get the one that the other player has sent `lag` frames ago into
   g_net_packet_in; ask for it again whenever `patience` has passed. Returns the one that this player has sent then, or 0 if
   nothing has come within `longest` or the other one has left. With player -1 only get ready for the first frame. */
gptr net_lib_exchange(int32_t player_arg, uint32_t patience, uint32_t longest) {
    uint32_t player = (uint32_t)player_arg;
    ICOUNT(13);
    if (player_arg == -1) {
        start_exchange();
        return 0;
    }
    ICOUNT(80);
    uint8_t number = U8(g_net_number), sent = number;
    uint32_t slot = U32(g_net_slot);
    net_send_numbered(player, number);
    gmemcpy(SENT(slot), U32(g_net_packet_out), PACKET_SIZE);
    uint8_t wanted = (uint8_t)(U8(g_net_number) - U8(g_net_lag)) & (NUMBERS - 1);
    slot = (U32(g_net_slot) - U32(g_net_lag)) & (SLOTS - 1);
    uint32_t start = net_time(), asked = start;
    do {
        net_lib_poll();
        while (!net_receive_packet(player)) {
            packet_arrived(player, &sent);
            IRQ_POLL_AT(0x6ACA7u);
        }
        ICOUNT(25);
        if (U16(RECEIVED(slot) + P_LENGTH) == NOT_THERE) {
            sent = 0xFF;
            if (net_time() - asked > patience) {
                gptr packet = U32(g_net_packet_out);
                U8(packet + P_DATA) = wanted;
                U8(packet + P_DATA + 1) = RESEND;
                U16(packet + P_LENGTH) = 2;
                net_send_packet(player);
                asked = net_time();
            }
        }
        if (net_time() - start > longest || net_has_left(player)) return 0;
        IRQ_POLL_AT(0x6AD32u);
    } while (U16(RECEIVED(slot) + P_LENGTH) == NOT_THERE);
    ICOUNT(60);
    gmemcpy(U32(g_net_packet_in), RECEIVED(slot), PACKET_SIZE);
    U16(RECEIVED(slot) + P_LENGTH) = NOT_THERE;
    U8(g_net_number) = (U8(g_net_number) + 1) & (NUMBERS - 1);
    U32(g_net_slot) = (U32(g_net_slot) + 1) & (SLOTS - 1);
    return SENT(slot);
}

/* Get ready for the first frame, and forget what has arrived before. */
void net_lib_wait(uint32_t player) {
    ICOUNT(15);
    net_lib_exchange(-1, 0, 0);
    while (!net_receive_packet(player)) IRQ_POLL_AT(0x6ADC6u);
}
