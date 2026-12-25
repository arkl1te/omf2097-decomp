/* Points and directions on a picture, for between.c, katana.c, poses.c, spin.c and victory.c. */
#pragma once
#include <math.h>

struct point { double x, y; };

static inline struct point plus(struct point a, struct point b) { return (struct point){a.x + b.x, a.y + b.y}; }
static inline struct point minus(struct point a, struct point b) { return (struct point){a.x - b.x, a.y - b.y}; }
static inline struct point times(struct point a, double n) { return (struct point){a.x * n, a.y * n}; }
static inline double dot(struct point a, struct point b) { return a.x * b.x + a.y * b.y; }
static inline double cross(struct point a, struct point b) { return a.x * b.y - a.y * b.x; }
static inline double length(struct point a) { return sqrt(dot(a, a)); }
static inline struct point middle(struct point a, struct point b) { return times(plus(a, b), 0.5); }

static inline double from_line(struct point p, struct point a, struct point b) {
    struct point way = minus(b, a);
    double part = dot(minus(p, a), way) / fmax(dot(way, way), 1e-9);
    return length(minus(p, plus(a, times(way, fmin(1, fmax(0, part))))));
}

/* Something that swings around `start`: where its end is after the part `t` of the way, from how it lies in the two pictures. */
static inline struct point swing_part(struct point start, struct point one, struct point two, double t) {
    double angle = atan2(one.y, one.x), turn = atan2(cross(one, two), dot(one, two)), size = length(one) + (length(two) - length(one)) * t;
    return plus(start, (struct point){size * cos(angle + turn * t), size * sin(angle + turn * t)});
}
/* The same halfway. */
static inline struct point swing(struct point start, struct point one, struct point two) { return swing_part(start, one, two, 0.5); }

/* The place in a picture, where a line goes from `own_a` to `own_b`, of what is seen at `p` when it goes from `a` to `b`. */
static inline struct point place_by_line(struct point p, struct point a, struct point b, struct point own_a, struct point own_b) {
    struct point way = minus(b, a), own_way = minus(own_b, own_a), at = minus(p, a);
    double along = dot(at, way) / dot(way, way), beside = cross(way, at) / length(way);
    struct point side = times((struct point){-own_way.y, own_way.x}, 1 / length(own_way));
    return plus(own_a, plus(times(own_way, along), times(side, beside)));
}

/* The same with three points, for what turns and bows. */
static inline struct point place_by_corners(struct point p, const struct point j[3], const struct point own[3]) {
    struct point across = minus(j[1], j[0]), down = minus(j[2], j[0]), at = minus(p, j[0]);
    double area = cross(across, down), u = cross(at, down) / area, v = cross(across, at) / area;
    return plus(own[0], plus(times(minus(own[1], own[0]), u), times(minus(own[2], own[0]), v)));
}
