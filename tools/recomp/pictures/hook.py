import sys
d=sys.argv[1]
p=d+'/src/fight.c'; s=open(p).read()
hook='''
#include <stdio.h>
#include <stdlib.h>
#include "runtime.h"
static int env_n(const char *n, int d) { const char *e = getenv(n); return e ? atoi(e) : d; }
static uint32_t hash(uint32_t h, gptr at, uint32_t n) { for (uint32_t i = 0; i < n; i++) h = (h ^ U8(at + i)) * 16777619u; return h; }
int test_dump;
static void test_hook(void) {
    static bool done; static int frame, after; static uint64_t last;
    uint32_t w = (uint32_t)env_n("T_WHO", 0);
    gptr h1 = U32(g_player1 + 4 * w), o = U32(g_player1 + 4 * (w ^ 1));
    if (getenv("T_LIST")) {
        FILE *f = fopen(getenv("T_LIST"), "wb");
        for (uint32_t i = 0; i < MOVES; i++) {
            gptr m = MOVE(h1, i);
            if (!U32(m + MOVE_SCRIPT)) continue;
            fprintf(stderr, "M %u cat %u ticks %d keys '%s' needs %04x then %u script %s VICTIM %s next %u\\n", i, move_category(m), I16(m + MOVE_TICKS), gstr(m + MOVE_KEYS), U16(m + MOVE_NEEDS), U8(m + MOVE_THEN), gstr(U32(m + MOVE_SCRIPT)), U32(m + MOVE_VICTIM) ? gstr(U32(m + MOVE_VICTIM)) : "-", U8(m + MOVE_NEXT) & 0x7F);
            for (uint32_t k = 0; k < U8(m + 0x0A); k++) { static uint8_t c[200][SCREEN_PITCH]; uint8_t id[2] = {(uint8_t)i, (uint8_t)k}; memset(c, 0, sizeof c); sprite_to_pixels(m + 0x0C + 16 * k, 160, 150, c); fwrite(id, 1, 2, f); fwrite(c, 1, sizeof c, f); }
        }
        fclose(f); exit(0);
    }
    if (U32(g_fight_wait)) return;
    if (!env_n("T_FREE", 0)) U8(o + HAR_INPUT) = INPUT_KEYS_RIGHT, U8(h1 + HAR_INPUT) = INPUT_KEYS_LEFT;
    else U8(o + HAR_INPUT) = U8(h1 + HAR_INPUT) = INPUT_COMPUTER;
    if (!done && ++frame > env_n("T_FROM", 40)) {
        done = true; test_dump = 1;
        for (int k = 0; k < 4; k++) U8(g_rand_index + k) = (uint8_t)(17 * k + 5);
        U32(h1 + HAR_IDLE_TIME) = U32(o + HAR_IDLE_TIME) = 0;
        if (!env_n("T_FREE", 0)) {
        int side = env_n("T_LEFT", 0) ? 1 : -1;
        U8(o + HAR_STATE) = STATE_STAND; U32(o + HAR_TICK) = 0;
        I32(o + HAR_X) = env_n("T_OX", 160) * 256; I32(o + HAR_Y) = 190 * 256; I32(o + HAR_SPEED_X) = 0;
        U8(o + HAR_FLAGS) |= HAR_ON_GROUND;
        if (env_n("T_HURT", 0)) I16(U32(g_pilot1 + 4 * w) + PILOT_HEALTH) = (int16_t)(I16(U32(g_pilot1 + 4 * w) + PILOT_HEALTH_MAX) * env_n("T_HURT", 0) / 100);
        if (env_n("T_KILL", 0)) I16(U32(g_pilot1 + 4 * (w ^ 1)) + PILOT_HEALTH) = 1;
        I32(h1 + HAR_X) = (I32(o + HAR_X) / 256 + side * env_n("T_DX", 30)) * 256;
        har_face(h1, side > 0); har_face(o, side < 0);
        int dy = env_n("T_DY", 0);
        I32(h1 + HAR_Y) = (190 - dy) * 256; I32(h1 + HAR_SPEED_Y) = env_n("T_VY", 0) * 256; I32(h1 + HAR_SPEED_X) = -side * env_n("T_VX", 0) * 256;
        if (dy) U8(h1 + HAR_FLAGS) &= (uint8_t)~HAR_ON_GROUND;
        if (env_n("T_MOVE", 0) == 1) { int k = env_n("T_JUMP", 0), super = k & 1, way = k >> 1; /* way: 0 up, 1 forward, 2 back */
            int32_t height = super ? 266 : 212, factor = 332 * height / 256, sx = way == 1 ? I32(h1 + HAR_WALK_FORWARD) * (factor / 256.0) : way == 2 ? -I32(h1 + HAR_WALK_BACK) * (factor / 256.0) : 0;
            if (har_faces_left(h1)) sx = -sx;
            U8(h1 + HAR_STATE) = STATE_JUMP; U32(h1 + HAR_TICK) = 0; I32(h1 + HAR_SPEED_Y) = I32(h1 + HAR_JUMP) * height / 256; I32(h1 + HAR_SPEED_X) = sx; U8(h1 + HAR_SIDE) |= HAR_MOVED;
            U16(h1 + HAR_JUMP_FLAGS) = (uint16_t)((U16(h1 + HAR_JUMP_FLAGS) & 0xF87F) | (way == 1 ? 0x100 : way == 2 ? 0x80 : 0) | super << 9);
            fprintf(stderr, "JUMP %d gravity %d sprite %d\\n", I32(h1 + HAR_JUMP), I32(h1 + HAR_GRAVITY), U8(h1 + HAR_JUMP_SPRITE)); }
        else har_start_move(h1, (uint32_t)env_n("T_MOVE", 39)), U32(h1 + HAR_TICK) = 0xFFFFFFFFu;
        }
    }
    if (!done) return;
    uint64_t now = now_ns();
    fprintf(stderr, "T %d state %d tick %d x %d y %d v %d %d opp %d %d x %d y %d ms %.1f frame %08x pos %08x\\n", after, U8(h1 + HAR_STATE), I32(h1 + HAR_TICK), I32(h1+HAR_X)/256, I32(h1+HAR_Y)/256, I32(h1 + HAR_SPEED_X), I32(h1 + HAR_SPEED_Y), U8(o + HAR_STATE), I32(o + HAR_TICK), I32(o+HAR_X)/256, I32(o+HAR_Y)/256, (now - last) / 1e6,
        hash(2166136261u, U32(g_frame_buffer) + 320 * 45, 320 * 155), hash(hash(2166136261u, h1 + 0x74, 0x80), o + 0x74, 0x80));
    last = now;
    if (after == env_n("T_PAUSE", -1)) { void kbd_key(int, int); extern int test_left; kbd_key(1, 1); kbd_key(1, 0); test_left = env_n("T_LEFT_FRAMES", 45); }
    if (++after > env_n("T_FRAMES", 60)) exit(0);
}
'''
a='static void run_frame(struct fight *f) {\n'; assert s.count(a)==1
s=s.replace(a,hook+a+'    test_hook();\n')
b='    gptr pilot1 = U32(g_pilot1), pilot2 = U32(g_pilot2);\n'; i=s.index('static void prepare_fight(struct fight *f) {'); j=s.index(b,i)+len(b)
s=s[:j]+'    U8(U32(g_pilot1) + PILOT_MODEL) = (uint8_t)env_n("T_R1", 8); U8(U32(g_pilot2) + PILOT_MODEL) = (uint8_t)env_n("T_R2", 0); U8(g_arena) = (uint8_t)env_n("T_ARENA", 0);\n'+s[j:]
s=s.replace('static void prepare_fight(struct fight *f) {\n','static int env_n(const char *n, int d);\nstatic void prepare_fight(struct fight *f) {\n',1)
open(p,'w').write(s)
p=d+'/runtime/host.c'; s=open(p).read()
s=s.replace('static const char *dump_dir;','static const char *dump_dir;\nextern int test_dump;',1).replace('if (dump_dir && frame_no','if (dump_dir && (test_dump || getenv("T_ALL")) && frame_no')
open(p,'w').write(s)
p=d+'/runtime/host.c'; s=open(p).read()
a='static void dump_drawn(int w, int h) {\n'; assert a in s
s=s.replace(a,a+'    fprintf(stderr, "W %d ms %.1f\\n", frame_no, now_ns() / 1e6);\n    if (test_left > 0 && !--test_left) exit(0);\n',1).replace('extern int test_dump;','extern int test_dump;\nint test_left;',1); open(p,'w').write(s)
p=d+'/src/poses.c'; s=open(p).read()
a='''    there[har_side(har)] = sprite ||'''; assert s.count(a)==1
s=s.replace(a,'    fprintf(stderr, "D side %u move %u tick %d letter %c shows %x later %x\\n", har_side(har), (m - MOVE(har, 0)) / 0x230, I32(har + HAR_TICK), 65 + (U16(m + MOVE_FLAGS) & 0x1F), sprite, poses_steps(har_side(har)));\n'+a)
s=s.replace('#include "poses.h"\n','#include "poses.h"\n#include <stdio.h>\n',1); open(p,'w').write(s)
p=d+'/src/animate.c'; s=open(p).read()
a='    draw_list_pose(look->place, pose, flags);\n'; assert s.count(a)==1
s=s.replace(a,a+'    comp(har, pose ? pose : sprite_shown(m), pose, m, pixel(I32(har + HAR_X)) + x, pixel(I32(har + HAR_Y)) + y, flags);\n',1)
b='/* Add a move\'s sprite to the draw list. */'; assert s.count(b)==1
s=s.replace(b,'''#include <stdio.h>
#include <stdlib.h>
extern int test_dump;
static void comp_one(gptr har, gptr sp, gptr m, int32_t x, int32_t y, uint32_t fl, int kind, int step) {
    static FILE *f; static uint8_t c[200][SCREEN_PITCH];
    if (!f) f = fopen(getenv("T_COMP"), "wb");
    sprite_to_pixels(sp, 160, 130, c);
    int32_t h[10] = {har_side(har), (int32_t)((m - MOVE(har, 0)) / 0x230), I32(har + HAR_TICK), U16(m + MOVE_FLAGS) & 0x1F, x, y, (int32_t)(fl & 5), kind, step, 0};
    fwrite(h, 4, 10, f); fwrite(c, 1, sizeof c, f); fflush(f);
}
static void comp(gptr har, gptr sp, gptr pose, gptr m, int32_t x, int32_t y, uint32_t fl) {
    if (!getenv("T_COMP") || !test_dump) return;
    comp_one(har, sp, m, x, y, fl, pose != 0, 0);
    for (uint32_t k = 1; k < poses_steps(har_side(har)); k++) comp_one(har, poses_later(har_side(har), k), m, x, y, fl, 2, (int)k);
}
'''+b,1); open(p,'w').write(s)
p=d+'/src/poses.c'; s=open(p).read()
s=s.replace('    jaguar_prepare(har);\n','    { extern uint64_t now_ns(void); uint64_t a = now_ns(); jaguar_prepare(har); fprintf(stderr, "PREPARE side %u model %d ms %.1f\\n", har_side(har), I16(har + HAR_MODEL), (now_ns() - a) / 1e6); }\n',1)
s=s.replace('    make_held(har, side);\n    spin','    { extern uint64_t now_ns(void); uint64_t a = now_ns(); make_held(har, side); fprintf(stderr, "THROW ms %.1f\\n", (now_ns() - a) / 1e6); }\n    spin',1)
open(p,'w').write(s)
import subprocess; subprocess.check_call(['python3','pin.py',d])

p=d+'/src/jaguar.c'; s=open(p).read(); a='const bool crouches = direction >= 4 && direction <= 6;'; assert s.count(a)==1
s=s.replace(a,'const bool crouches = getenv("T_DOWN") || (direction >= 4 && direction <= 6);'); open(p,'w').write(s)

p=d+'/src/glide.c'; s=open(p).read()
a='        if (p->only_sideways || !pearl_scene_draw('; assert s.count(a)==1
s=s.replace(a,'        if (!p->only_sideways && p->thing >= GLIDE_ROBOT && p->thing < GLIDE_ANIMATION) count_robot[p->thing - GLIDE_ROBOT]++;  /* T_COUNT */\n'+a)
a='static void scene_put('; assert s.count(a)==1
s=s.replace(a,'#include <stdio.h>\n#include <stdlib.h>\nstatic int count_robot[2];\n'+a)
a='    trail_picture_begin();\n    rain_robots_clear();\n'; assert s.count(a)==1
s=s.replace(a,'    count_robot[0] = count_robot[1] = 0;\n'+a)
a='    particles_rain_into(window, left, top, bare);\n'; assert s.count(a)==1
s=s.replace(a,'    if (getenv("T_COUNT") && (count_robot[0] > 1 || count_robot[1] > 1)) fprintf(stderr, "MANY %d %d parts %d at_once %d part %.2f\\n", count_robot[0], count_robot[1], shown->count, at_once, progress(now));\n'+a)
open(p,'w').write(s)

p=d+'/src/fight.c'; s=open(p).read()
a='static void run_frame(struct fight *f) {\n    test_hook();\n'; assert s.count(a)==1
s=s.replace(a,'''gptr jaguar_sprite(uint32_t side, uint32_t i);
static void test_check(void) {   /* T_CHECK */
    static uint32_t was[2]; static int ticks, rounds;
    if (!getenv("T_CHECK")) return;
    if (!U32(g_fight_wait) && ++ticks % 500 == 0) fprintf(stderr, "CHECK %d ticks\\n", ticks);
    for (uint32_t side = 0; side < 2; side++) {
        uint32_t h = 2166136261u;
        if (I16(U32(g_player1 + 4 * side) + HAR_MODEL) != 0) continue;
        for (uint32_t i = 0; i < 200; i++) { gptr sp = jaguar_sprite(side, i); if (sp && U32(sp) ) h = hash(hash(h, sp, 16), U32(sp + SPRITE_DATA), U16(sp + SPRITE_SIZE)); }
        if (h != was[side]) fprintf(stderr, "PICTURES side %u %08x -> %08x at tick %d\\n", side, was[side], h, ticks), was[side] = h;
    }
}
'''+a+'    test_check();\n'); open(p,'w').write(s)
