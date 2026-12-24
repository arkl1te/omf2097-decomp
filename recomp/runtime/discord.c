/* Discord Rich Presence: shows what the player is doing on their Discord profile (src/presence.c writes the texts).
 *
 * The Discord app on this computer listens on a Unix socket, on Windows on a named pipe. Each packet is two little-endian numbers,
 * the kind and the length, and then JSON. A thread of its own does all of this, so the game never waits for Discord, which can be
 * started and closed at any time. When the game ends its connection closes, and Discord removes what it showed.
 *
 *   OMF_DISCORD=0       off; 1: on even without a window (see discord_start)
 *   OMF_DISCORD_ID=ID   another application than APPLICATION_ID
 *   OMF_LOG_DISCORD=1   log what is sent
 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#endif
#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "runtime.h"

/* The application at https://discord.com/developers/applications: its name is what Discord says is played, and it has the pictures.
   The number isn't a secret. Without one nothing is sent. */
#define APPLICATION_ID "1585568620535091263"

enum { HANDSHAKE = 0, FRAME = 1, CLOSE = 2, PING = 3, PONG = 4 };
enum { MOST_BYTES = 64 * 1024 };
enum { LOOK_EVERY = 500, TRY_EVERY = 15000, SEND_EVERY = 4000 /* Discord takes five in 20 seconds */ };       /* ms */

static const char *application;
static bool log_packets;
static SDL_Mutex *lock;                                 /* for the next two */
static char wanted[DISCORD_ACTIVITY_SIZE];
static unsigned wanted_number;                          /* goes up with each new one */

/* ---- the connection ------------------------------------------------------- */
/* pipe_open: to Discord, NO_PIPE if it isn't running. pipe_wait: whether something has come (or the connection has ended) within
   `ms`. pipe_write and pipe_read: as many bytes as go at once, 0 or less when the connection has ended or Discord doesn't answer. */
enum { ANSWER_WITHIN = 5000 };                          /* ms: never hang on a Discord that doesn't */

#ifdef _WIN32
typedef HANDLE pipe_t;
#define NO_PIPE INVALID_HANDLE_VALUE

static pipe_t pipe_open(void) {
    for (int i = 0; i < 10; i++) {
        char name[32];
        snprintf(name, sizeof name, "\\\\.\\pipe\\discord-ipc-%d", i);
        pipe_t pipe = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (pipe != NO_PIPE) return pipe;
    }
    return NO_PIPE;
}

static bool pipe_wait(pipe_t pipe, int ms) {
    for (uint64_t until = SDL_GetTicks() + (uint64_t)ms;; SDL_Delay(20)) {
        DWORD come;
        if (!PeekNamedPipe(pipe, NULL, 0, NULL, &come, NULL) || come) return true;
        if (SDL_GetTicks() >= until) return false;
    }
}

static int pipe_write(pipe_t pipe, const void *bytes, size_t size) {
    DWORD n;
    return WriteFile(pipe, bytes, (DWORD)size, &n, NULL) ? (int)n : -1;
}

static int pipe_read(pipe_t pipe, void *bytes, size_t size) {
    DWORD n;
    return pipe_wait(pipe, ANSWER_WITHIN) && ReadFile(pipe, bytes, (DWORD)size, &n, NULL) ? (int)n : -1;
}

static void pipe_close(pipe_t pipe) { CloseHandle(pipe); }
#else
typedef int pipe_t;
#define NO_PIPE (-1)

/* Discord's socket, also of its Flatpak and Snap packages and of Vesktop. */
static pipe_t pipe_open(void) {
    static const char *const variables[] = {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP"};
    static const char *const places[] = {"", "app/com.discordapp.Discord/", "app/com.discordapp.DiscordCanary/", "snap.discord/",
                                         ".flatpak/dev.vencord.Vesktop/xdg-run/"};
    const char *folder = NULL;
    for (size_t i = 0; i < SDL_arraysize(variables) && !folder; i++) folder = getenv(variables[i]);
    if (!folder) folder = "/tmp";
    for (size_t place = 0; place < SDL_arraysize(places); place++)
        for (int i = 0; i < 10; i++) {
            struct sockaddr_un address = {.sun_family = AF_UNIX};
            int n = snprintf(address.sun_path, sizeof address.sun_path, "%s/%sdiscord-ipc-%d", folder, places[place], i);
            if (n >= (int)sizeof address.sun_path) continue;
            int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
            if (fd < 0) return NO_PIPE;
            if (!connect(fd, (struct sockaddr *)&address, sizeof address)) {
                struct timeval most = {.tv_sec = ANSWER_WITHIN / 1000};
                setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &most, sizeof most);
                setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &most, sizeof most);
                return fd;
            }
            close(fd);
        }
    return NO_PIPE;
}

static bool pipe_wait(pipe_t pipe, int ms) {
    struct pollfd p = {.fd = pipe, .events = POLLIN};
    return poll(&p, 1, ms) > 0;
}

static int pipe_write(pipe_t pipe, const void *bytes, size_t size) { return (int)send(pipe, bytes, size, MSG_NOSIGNAL); }
static int pipe_read(pipe_t pipe, void *bytes, size_t size) { return (int)recv(pipe, bytes, size, 0); }
static void pipe_close(pipe_t pipe) { close(pipe); }
#endif

static bool write_all(pipe_t pipe, const void *bytes, size_t size) {
    for (const char *p = bytes; size;) {
        int n = pipe_write(pipe, p, size);
        if (n <= 0) return false;
        p += n;
        size -= (size_t)n;
    }
    return true;
}

static bool read_all(pipe_t pipe, void *bytes, size_t size) {
    for (char *p = bytes; size;) {
        int n = pipe_read(pipe, p, size);
        if (n <= 0) return false;
        p += n;
        size -= (size_t)n;
    }
    return true;
}

/* ---- packets --------------------------------------------------------------- */
static bool packet_send(pipe_t pipe, uint32_t kind, const char *text, uint32_t length) {
    static struct packet { uint32_t kind, length; char text[MOST_BYTES]; } packet;             /* sent at once, as Discord may expect */
    packet.kind = SDL_Swap32LE(kind);
    packet.length = SDL_Swap32LE(length);
    memcpy(packet.text, text, length);
    if (log_packets) logmsg("discord: sent %u %.*s", kind, (int)length, text);
    return write_all(pipe, &packet, offsetof(struct packet, text) + length);
}

/* Take a packet; its text ends with a 0. */
static bool packet_read(pipe_t pipe, uint32_t *kind, char *text, uint32_t *length) {
    uint32_t header[2];
    if (!read_all(pipe, header, sizeof header)) return false;
    *kind = SDL_Swap32LE(header[0]);
    *length = SDL_Swap32LE(header[1]);
    if (*length >= MOST_BYTES || !read_all(pipe, text, *length)) return false;
    text[*length] = 0;
    if (log_packets) logmsg("discord: got %u %.300s", *kind, text);
    return true;
}

enum ending { LOST, REFUSED };

/* Talk to Discord until the connection ends. */
static enum ending talk(pipe_t pipe, char *text) {
    static char shown[DISCORD_ACTIVITY_SIZE];
    shown[0] = 0;
    uint32_t kind, length;
    int n = snprintf(text, MOST_BYTES, "{\"v\":1,\"client_id\":\"%s\"}", application);
    if (!packet_send(pipe, HANDSHAKE, text, (uint32_t)n) || !packet_read(pipe, &kind, text, &length)) return LOST;
    if (kind == CLOSE) {
        logmsg("discord: refused the application %s: %.200s", application, text);
        return REFUSED;
    }
    logmsg("discord: connected");
    unsigned sent = 0;                                  /* number of the last one */
    uint64_t sent_at = 0;
    bool error_logged = false;
    for (;;) {
        if (pipe_wait(pipe, LOOK_EVERY)) {
            if (!packet_read(pipe, &kind, text, &length) || kind == CLOSE) return LOST;
            if (kind == PING && !packet_send(pipe, PONG, text, length)) return LOST;
            if (kind == FRAME && strstr(text, "\"evt\":\"ERROR\"") && !error_logged) {
                logmsg("discord: %.300s", text);
                error_logged = true;
            }
        }
        if (sent_at && SDL_GetTicks() - sent_at < SEND_EVERY) continue;
        SDL_LockMutex(lock);
        bool news = wanted_number != sent && strcmp(wanted, shown);     /* it may have changed back meanwhile */
        sent = wanted_number;
        if (news) memcpy(shown, wanted, sizeof shown);
        n = snprintf(text, MOST_BYTES, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"%u\",\"args\":{\"pid\":%d,\"activity\":%s}}", sent, (int)getpid(), wanted);
        SDL_UnlockMutex(lock);
        if (!news) continue;
        if (!packet_send(pipe, FRAME, text, (uint32_t)n)) return LOST;
        sent_at = SDL_GetTicks();
    }
}

static int SDLCALL discord_thread(void *unused) {
    (void)unused;
    char *text = malloc(MOST_BYTES);
    while (text) {
        pipe_t pipe = pipe_open();
        if (pipe != NO_PIPE) {
            enum ending ending = talk(pipe, text);
            pipe_close(pipe);
            if (ending == REFUSED) break;               /* it would only do so again */
            logmsg("discord: connection lost");
        }
        SDL_Delay(TRY_EVERY);
    }
    free(text);
    return 0;
}

/* Show `activity`, a JSON object as Discord's documentation of SET_ACTIVITY describes it. */
void discord_show(const char *activity) {
    if (!lock) return;
    SDL_LockMutex(lock);
    snprintf(wanted, sizeof wanted, "%s", activity);
    wanted_number++;
    SDL_UnlockMutex(lock);
}

/* `visible`: the game has a window that somebody sees. Without one (tests) nothing is shown on Discord unless OMF_DISCORD=1.
   Returns whether anything will be. */
bool discord_start(bool visible) {
    const char *on = getenv("OMF_DISCORD"), *id = getenv("OMF_DISCORD_ID");
    application = id ? id : APPLICATION_ID;
    if (on ? !atoi(on) : !visible) return false;
    if (!*application || application[strspn(application, "0123456789")]) return false;
    log_packets = getenv("OMF_LOG_DISCORD") != NULL;
    lock = SDL_CreateMutex();
    SDL_Thread *thread = lock ? SDL_CreateThread(discord_thread, "discord", NULL) : NULL;
    if (!thread) return false;
    SDL_DetachThread(thread);
    return true;
}
