# trace.py DIR: after hook.py. Every picture that reaches the window leaves a line in $T_TRACE.
import sys
d=sys.argv[1]
def edit(p,rs):
    s=open(d+p).read()
    for a,b in rs:
        assert s.count(a)==1,(p,s.count(a),a); s=s.replace(a,b)
    open(d+p,'w').write(s)
edit('/src/glide.c',[
('/* The frame goes to the screen now. What moves starts','''#include <stdio.h>
#include <stdlib.h>
FILE *trace_file(void) { static FILE *f; static bool tried; if (!tried && getenv("T_TRACE")) f = fopen(getenv("T_TRACE"), "w"); tried = true; return f; }
int trace_frame;                        /* the number of the frame that is drawn */
static int trace_shown;
char trace_what[2][160];                /* each robot in it */
static char trace_seen[2][160];
/* The frame goes to the screen now. What moves starts'''),
('    double now = seconds(), part = gliding ? glided(now) : 1;\n    double took','    if (trace_file()) { fprintf(trace_file(), "F %d t %.1f before: progress %.2f lasted %.1f of %.1f | wanted %d | %s | %s\\n", trace_frame, seconds() * 1e3, progress(seconds()), (seconds() - began) * 1e3, lasts * 1e3, taking_apart, trace_what[0], trace_what[1]); trace_shown = trace_frame; memcpy(trace_seen, trace_what, sizeof trace_seen); }\n    double now = seconds(), part = gliding ? glided(now) : 1;\n    double took'),
('    if (!gliding) return false;\n    double now = seconds(), part = glided(now);\n    if (now','    if (!gliding) { if (trace_file()) fprintf(trace_file(), "W %d t %.1f OWN not gliding | %s | %s\\n", trace_shown, seconds() * 1e3, trace_seen[0], trace_seen[1]); return false; }\n    double now = seconds(), part = glided(now);\n    if (now'),
('    if (changed > WIDTH * HEIGHT / 4 && !in_pause) {\n        gliding = false;','    if (changed > WIDTH * HEIGHT / 4 && !in_pause) {\n        gliding = false;\n        if (trace_file()) fprintf(trace_file(), "W %d t %.1f GIVES UP changed %u\\n", trace_shown, now * 1e3, changed);'),
('    scene_put(window, now, left, top, 0);\n    if (!changed) return true;','''    if (trace_file()) fprintf(trace_file(), "W %d t %.1f PUT progress %.2f changed %u at_once %d shake %d %d | %s | %s\\n", trace_shown, now * 1e3, progress(now), changed, at_once, dx, dy, trace_seen[0], trace_seen[1]);
    scene_put(window, now, left, top, 0);
    if (trace_file() && changed) {
        int32_t on[2] = {0, 0}, x0 = WIDTH, y0 = HEIGHT, x1 = 0, y1 = 0;
        for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
            if (!is_other(screen, i)) continue;
            int32_t x = i % WIDTH, y = i / WIDTH;
            x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            if (screen[i] && screen[i] < 96) on[screen[i] / 48]++;
        }
        fprintf(trace_file(), "O %d over it: %u pixels in %d..%d x %d..%d, with colours of robots: %d and %d\\n", trace_shown, changed, x0, x1, y0, y1, on[0], on[1]);
    }
    if (!changed) return true;'''),
('        if (p->only_sideways || !pearl_scene_draw(','        if (trace_file() && !p->only_sideways && p->thing >= GLIDE_ROBOT && p->thing < GLIDE_ANIMATION) fprintf(trace_file(), "S %d robot %d step %d/%d at %d %d size %d %d\\n", trace_shown, p->thing - GLIDE_ROBOT, p->step, p->steps, x, y, p->width, p->height);\n        if (p->only_sideways || !pearl_scene_draw('),
('    if (now - began > lasts + 0.1 && !poses_there()) {','    if (trace_file() && now - began > lasts + 0.1) fprintf(trace_file(), "L %d late by %.0f ms, kept %d\\n", trace_shown, (now - began - lasts) * 1e3, poses_there());\n    if (now - began > lasts + 0.1 && !poses_there()) {'),
])
edit('/src/poses.c',[('gptr poses_picture(gptr har, gptr m) {\n','''gptr poses_picture_(gptr har, gptr m);
extern int trace_frame; extern char trace_what[2][160];
gptr poses_picture(gptr har, gptr m) {
    gptr s = poses_picture_(har, m); uint32_t side = har_side(har);
    if (!side) trace_frame++;
    int32_t n = jaguar_made(side, s);
    snprintf(trace_what[side], 160, "model %d move %u tick %d %c %s steps %u first %d frozen %u dir %u speed %d", I16(har + HAR_MODEL), (m - MOVE(har, 0)) / 0x230, I32(har + HAR_TICK), 65 + (U16(m + MOVE_FLAGS) & 0x1F), s ? n >= 0 ? "MADE" : "OTHER" : "OWN", poses_steps(side), n, U32(har + HAR_FROZEN), U8(har + HAR_DIRECTION), I32(har + HAR_SPEED_Y));
    return s;
}
gptr poses_picture_(gptr har, gptr m) {
''')])
# the stages in which the pictures are made
s=open(d+'/src/jaguar.c').read()
a='    for (int32_t i = 0; i < JAGUAR_FLIPS; i++)\n        sprite_from_pixels('; assert s.count(a)==1
s=s.replace(a,'''    if (getenv("T_STAGES")) {
        FILE *f = fopen(getenv("T_STAGES"), "wb");
        for (int32_t kind = 0; kind < KINDS; kind++) for (int32_t i = 0; i < (kind == FLIP ? FLIP_POSES : poses_of(&kinds[kind])); i++) {
            int32_t h[4] = {1, kind, i, JOINTS}; double js[JOINTS][2]; for (int k = 0; k < JOINTS; k++) js[k][0] = bodies[kind][i].joints[k].x, js[k][1] = bodies[kind][i].joints[k].y;
            uint32_t hidden = kinds[kind].pose ? hidden_in(kind, i) : 0; fwrite(h, 4, 4, f); fwrite(&hidden, 4, 1, f); fwrite(js, 16, JOINTS, f); fwrite(bodies[kind][i].picture, 1, sizeof(picture), f); fwrite(bodies[kind][i].parts, 1, sizeof(picture), f);
        }
        for (int32_t i = 0; i < way_count + JAGUAR_FLIPS; i++) {
            int32_t h[6] = {2, i < way_count ? ways[i].kind : FLIP, 0, 0, 0, 0}; if (i < way_count) h[2] = ways[i].from, h[3] = ways[i].to, h[4] = ways[i].part, h[5] = ways[i].parts; else h[4] = i - way_count + 1, h[5] = JAGUAR_FLIPS + 1;
            fwrite(h, 4, 6, f); fwrite(i < way_count ? made[i] : flips[i - way_count], 1, sizeof(picture), f); fwrite(origins[i < way_count ? i : JAGUAR_WAYS + i - way_count], 3, HEIGHT * WIDTH, f);
        }
        fclose(f);
    }
'''+a).replace('#include <stdlib.h>','#include <stdio.h>\n#include <stdlib.h>',1)
open(d+'/src/jaguar.c','w').write(s)
