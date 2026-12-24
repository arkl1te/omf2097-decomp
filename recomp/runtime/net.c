/* Stand-in for the network drivers of the original (NETIPX.EXE, NETMODEM.EXE and the Challenge Arena, NETARENA.EXE), which
 * connect two machines, start the game with the address of a block of memory and then serve one software interrupt.
 * This one sends the same packets over UDP.
 *
 *   OMF_NET=PLAYER,HOST[:PORT][,NAME[,LAG]]
 *
 * PLAYER is 1 or 2, HOST the other machine. Player 1 listens on UDP port PORT (2097), player 2 on the next one; with a HOST on
 * this machine nobody else can reach them. LAG is how many frames the players' input is delayed, 0 to 5; player 1's counts for both.
 *
 * For tests OMF_NET_LOSS=N loses N of 100 packets that arrive, and OMF_NET_DELAY=N keeps them for N ms.
 */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os.h"
#include "runtime.h"

/* The block, as src/netlib.c reads it. Addresses in it are in the form segment:offset. */
enum { BLOCK = NET_BLOCK, B_VECTOR = 0x00, B_VERSION = 0x02, B_PLAYER = 0x04, B_PLAYERS = 0x06, B_COMMAND = 0x08, B_ARGUMENT = 0x0A, B_RESULT = 0x0C,
       B_LAG = 0x12, B_GONE = 0x34 /* a byte per player, from 1 on */, B_TEXT = 0x5C, B_STATUS = 0x98, B_UNUSED = 0x9C, B_TEXTS = 0xA0,
       B_RECEIVED = 0xA4, B_TO_SEND = 0x2F2, B_NAME = 0x540, B_SIZE = 0x700 };
enum { P_LENGTH = 0x02, P_DATA = 0x0A, PACKET_SIZE = 0x24E, MOST_DATA = PACKET_SIZE - P_DATA };
enum { POLL = 0, SEND = 1, RECEIVE = 2, VERSION = 100, NOTHING = 1 };
enum { STATUS = BLOCK + B_SIZE, S_OWN_NAME = 0x00, S_OTHER_NAME = 0x10, NAME_SIZE = 0x10, STATUS_SIZE = 0x40, UNUSED = STATUS + STATUS_SIZE,
       TEXTS = UNUSED + 0x40, TEXT_SLOTS = 20, TEXT_SIZE = 0x50, TEXT_SHOWN = 0x11 };
enum { PORT = 2097, MOST_LAG = 5 };
#define ARENA_NAME 0x81240u              /* "Epic Challenge Arena, ..", 210 letters: the game compares it with the one in the block */

/* What goes over the network: a letter for the kind, then the data. */
enum { HELLO = 'H' /* whether the other one's was seen, the lag, the name */, DATA = 'D', BYE = 'B' };
struct datagram { uint64_t due; int size; uint8_t bytes[1 + MOST_DATA]; };

#ifdef _WIN32
#define poll WSAPoll
#define RECEIVE_FLAGS 0                 /* the socket itself never waits, see socket_set_up */
typedef SOCKET socket_t;

static void sockets_start(void) {
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) fatal("network: Windows has no sockets");
}

static bool socket_set_up(socket_t s) { return !ioctlsocket(s, FIONBIO, &(u_long){1}); }
static bool other_not_there(void) { return WSAGetLastError() == WSAECONNRESET || WSAGetLastError() == WSAEWOULDBLOCK; }

static const char *socket_error(void) {
    static char text[32];
    snprintf(text, sizeof text, "Windows error %d", WSAGetLastError());
    return text;
}
#else
#define INVALID_SOCKET (-1)
#define RECEIVE_FLAGS MSG_DONTWAIT
typedef int socket_t;

static void sockets_start(void) {}
static bool socket_set_up(socket_t s) { return !fcntl(s, F_SETFD, FD_CLOEXEC); }
static bool other_not_there(void) { return errno == ECONNREFUSED || errno == EAGAIN; }
static const char *socket_error(void) { return strerror(errno); }
#endif

static socket_t sock = INVALID_SOCKET;
static int player, lag, loss, empty_looks;
static unsigned packets_sent, packets_received, packets_lost;
static uint64_t delay_time;
static char name[NAME_SIZE];
static bool log_packets;                /* OMF_LOG_NET */
static bool seen;                       /* a hello of the other player */
static struct datagram waiting[256];    /* what has arrived, in this order */
static unsigned first_waiting, end_waiting;

static void send_bytes(const void *bytes, size_t size) {
    if (send(sock, bytes, size, 0) < 0 && !other_not_there()) logmsg("network: %s", socket_error());
}

static void send_hello(void) {
    uint8_t hello[3 + NAME_SIZE] = {HELLO, seen, (uint8_t)lag};
    memcpy(hello + 3, name, NAME_SIZE);
    send_bytes(hello, sizeof hello);
}

/* Take what has arrived from the socket, waiting up to `ms` if there is nothing. */
static void collect(int ms) {
    struct pollfd p = {.fd = sock, .events = POLLIN};
    if (poll(&p, 1, ms) <= 0) return;
    while (end_waiting - first_waiting < 256) {
        struct datagram *d = &waiting[end_waiting % 256];
        d->size = (int)recv(sock, (void *)d->bytes, sizeof d->bytes, RECEIVE_FLAGS);
        if (d->size < 0) return;                       /* also when the other game isn't running yet: ECONNREFUSED */
        if (d->size < 1) continue;
        if (rand() % 100 < loss) { packets_lost++; continue; }
        d->due = now_ns() + delay_time;
        end_waiting++;
    }
}

static void other_gone(void) { WR8(BLOCK + B_GONE + 3 - player, 1); }

/* The next packet with data for the game, or NULL. Answers what is meant for this driver. */
static struct datagram *next_data(void) {
    while (first_waiting != end_waiting && waiting[first_waiting % 256].due <= now_ns()) {
        struct datagram *d = &waiting[first_waiting++ % 256];
        if (d->bytes[0] == DATA) return d;
        if (d->bytes[0] == BYE) other_gone();
        if (d->bytes[0] == HELLO && d->size >= 2 && !d->bytes[1]) send_hello();      /* mine got lost */
    }
    return NULL;
}

static void say_goodbye(void) {
    uint8_t bye = BYE;
    for (int i = 0; i < 3; i++) send_bytes(&bye, 1);
    logmsg("network: %u packets sent, %u received, %u lost", packets_sent, packets_received, packets_lost);
}

/* Exchange names with the other machine; the game only starts once both are there. */
static void meet(void) {
    fprintf(stderr, "omf: waiting for the other player\n");
    char other[NAME_SIZE + 1] = "";
    for (bool ready = false; !ready;) {
        send_hello();
        for (uint64_t until = now_ns() + 100000000ull; !ready && now_ns() < until;) {
            host_pump();
            host_present();
            if (quit_requested) exit(0);
            collect(10);
            while (!ready && first_waiting != end_waiting && waiting[first_waiting % 256].due <= now_ns()) {
                struct datagram *d = &waiting[first_waiting % 256];
                if (d->bytes[0] == DATA && seen) { ready = true; break; }         /* it has begun; the game gets this one */
                first_waiting++;
                if (d->bytes[0] != HELLO || d->size != 3 + NAME_SIZE) continue;
                if (!seen) seen = true, send_hello();
                memcpy(other, d->bytes + 3, NAME_SIZE);
                if (player == 2 && d->bytes[2] <= MOST_LAG) lag = d->bytes[2];
                ready = d->bytes[1];
            }
        }
    }
    send_hello();
    for (char *c = other; *c; c++) if (*c < ' ' || *c > '~') *c = '?';
    other[NAME_SIZE - 1] = 0;
    memcpy(mem + STATUS + S_OTHER_NAME, other, NAME_SIZE);
    logmsg("network: playing against %s, lag %d", other, lag);
}

/* The number at the end of a packet, or the one it asks for (*). */
static void log_packet(const char *what, const uint8_t *data, int size) {
    bool asks = size > 1 && data[size - 1] == 0xFF;
    if (log_packets) logmsg("network: %s %d%s, %d bytes", what, size ? data[size - 1 - asks] : -1, asks ? "*" : "", size);
}

static uint32_t far_address(uint32_t linear) { return linear >> 4 << 16 | (linear & 15); }

/* With OMF_NET: connect, and fill in the block. The game finds it by the argument "!" and its address, see host.c. */
void net_driver_start(void) {
    const char *setting = getenv("OMF_NET");
    if (!setting) return;
    char host[256] = "";
    char given[64] = "";
    int fields = sscanf(setting, "%d,%255[^,],%63[^,],%d", &player, host, given, &lag);
    if (fields < 2 || player < 1 || player > 2 || lag < 0 || lag > MOST_LAG)
        fatal("OMF_NET must be PLAYER,HOST[:PORT][,NAME[,LAG]]: player 1 or 2, lag 0 to %d", MOST_LAG);
    snprintf(name, sizeof name, "%.15s", fields > 2 ? given : player == 1 ? "PLAYER 1" : "PLAYER 2");
    if (getenv("OMF_NET_LOSS")) loss = atoi(getenv("OMF_NET_LOSS"));
    if (getenv("OMF_NET_DELAY")) delay_time = strtoull(getenv("OMF_NET_DELAY"), NULL, 10) * 1000000ull;
    log_packets = getenv("OMF_LOG_NET") != NULL;
    srand((unsigned)now_ns() + (unsigned)player);

    int first_port = PORT;
    char *colon = strchr(host, ':'), port[16];
    if (colon) *colon = 0, first_port = atoi(colon + 1);
    if (first_port < 1 || first_port > 65534) fatal("network: bad port");
    snprintf(port, sizeof port, "%d", first_port + 2 - player);
    sockets_start();
    struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_DGRAM}, *found;
    int error = getaddrinfo(host, port, &hints, &found);
    if (error) fatal("network: %s: %s", host, gai_strerror(error));
    struct sockaddr_in peer = *(struct sockaddr_in *)found->ai_addr, own = {.sin_family = AF_INET, .sin_port = htons((uint16_t)(first_port + player - 1))};
    freeaddrinfo(found);
    bool here = ntohl(peer.sin_addr.s_addr) >> 24 == 127;
    own.sin_addr.s_addr = htonl(here ? INADDR_LOOPBACK : INADDR_ANY);
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET || !socket_set_up(sock) || bind(sock, (struct sockaddr *)&own, sizeof own) || connect(sock, (struct sockaddr *)&peer, sizeof peer))
        fatal("network: port %d: %s", first_port + player - 1, socket_error());

    memset(mem + BLOCK, 0, TEXTS + TEXT_SLOTS * TEXT_SIZE - BLOCK);
    meet();
    WR16(BLOCK + B_VECTOR, NET_VECTOR);
    WR16(BLOCK + B_VERSION, VERSION);
    WR16(BLOCK + B_PLAYER, (uint16_t)player);
    WR16(BLOCK + B_PLAYERS, 2);
    WR16(BLOCK + B_LAG, (uint16_t)lag);
    WR32(BLOCK + B_STATUS, far_address(STATUS));
    WR32(BLOCK + B_UNUSED, far_address(UNUSED));
    WR32(BLOCK + B_TEXTS, far_address(TEXTS));
    strcpy((char *)mem + BLOCK + B_NAME, (char *)mem + ARENA_NAME);
    memcpy(mem + STATUS + S_OWN_NAME, name, NAME_SIZE);
    for (int i = 0; i < TEXT_SLOTS; i++) WR8(TEXTS + i * TEXT_SIZE + TEXT_SHOWN, 1);
    atexit(say_goodbye);
}

/* The game's calls: interrupt NET_VECTOR. */
void net_driver_call(void) {
    uint16_t command = RD16(BLOCK + B_COMMAND);
    if (SELFTEST) { selftest_net(command); return; }
    note_write(BLOCK, B_TO_SEND);
    if (sock == INVALID_SOCKET) return;
    if (RD8(BLOCK + B_TEXT)) {                          /* for the other players in the arena, but here is none */
        logmsg("network: %.60s", (char *)mem + BLOCK + B_TEXT);
        WR8(BLOCK + B_TEXT, 0);
    }
    collect(0);
    if (command == SEND) {
        uint32_t size = RD16(BLOCK + B_TO_SEND + P_LENGTH);
        if (size > MOST_DATA) return;
        uint8_t bytes[1 + MOST_DATA] = {DATA};
        memcpy(bytes + 1, mem + BLOCK + B_TO_SEND + P_DATA, size);
        send_bytes(bytes, 1 + size);
        packets_sent++;
        log_packet("send", bytes + 1, (int)size);
        empty_looks = 0;
    }
    if (command == RECEIVE) {
        struct datagram *d = next_data();
        if (!d && ++empty_looks > 1) {                  /* the game keeps looking until something comes: don't spin */
            os_sleep(300000);
            collect(0);
        }
        if (!d) d = next_data();
        WR16(BLOCK + B_RESULT, d ? 0 : NOTHING);
        if (!d) return;
        empty_looks = 0;
        packets_received++;
        log_packet("get", d->bytes + 1, d->size - 1);
        WR16(BLOCK + B_RECEIVED + P_LENGTH, (uint16_t)(d->size - 1));
        memcpy(mem + BLOCK + B_RECEIVED + P_DATA, d->bytes + 1, (size_t)(d->size - 1));
    }
}
