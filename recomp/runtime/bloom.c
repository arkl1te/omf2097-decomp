/* Halos around lightning, shots, flames and explosions, in high dynamic range. Not part of the original.
 *
 * src/glow.c says how strongly each pixel shines. That light is drawn into a picture of its own, in linear light and with
 * floating point, so that it can be brighter than white. It is made smaller step by step, down to 20 x 15, and on the way back
 * all sizes are added up: the small ones make the wide, faint part of a halo, the large ones the bright part close by. The sum is
 * added to the game's picture, and a curve brings everything back to what a screen can show. The curve leaves pixels without
 * any added light exactly as they were.
 *
 * While a flash colours the whole screen the picture is blurred as well (glow_flash in src/glow.c). */
#include "bloom.h"

#include "../src/glow.h"
#include "runtime.h"

enum { SIZES = 6, WIDTH = 640, HEIGHT = 480 };          /* square pixels, unlike the game's: halos are round */
static GLuint textures[SIZES], targets[SIZES];
static GLuint blurred[2], blur_targets[2];              /* the whole picture; the second one is for half of the work */
static GLuint light, shrink, grow, show, plain, smear;  /* programs */
static bool ready;

#define SHADER "#version 330 core\n"

static const char *const vertex =
    SHADER
    "out vec2 at, uv;\n"                                /* the same place, with 0 at the bottom and at the top */
    "void main() {\n"
    "  at = vec2(float(gl_VertexID & 1), float((gl_VertexID >> 1) & 1));\n"
    "  uv = vec2(at.x, 1.0 - at.y);\n"
    "  gl_Position = vec4(at * 2.0 - 1.0, 0.0, 1.0);\n"
    "}\n";

/* The game's picture with the layer over it, and the light it gives off. */
#define PICTURE \
    SHADER \
    "in vec2 at, uv;\n" \
    "out vec4 color;\n" \
    "uniform sampler2D frame, layer, layer_light;\n" \
    "uniform vec2 scale;\n" \
    "uniform bool layered;\n" \
    "vec3 linear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }\n" \
    "void picture(out vec3 seen, out vec3 shines) {\n" \
    "  const float ONE = 255.0 / 64.0;\n"               /* GLOW_ONE */ \
    "  vec4 f = texture(frame, uv * scale);\n" \
    "  seen = f.rgb;\n" \
    "  shines = linear(f.rgb) * f.a * ONE;\n" \
    "  if (layered) {\n" \
    "    vec4 l = texture(layer, uv);\n"                /* its colours are multiplied by the opacity already */ \
    "    seen = seen * (1.0 - l.a) + l.rgb;\n" \
    "    shines = shines * (1.0 - l.a) + linear(l.rgb) * texture(layer_light, uv).r * ONE;\n" \
    "  }\n" \
    "}\n"

static const char *const light_source =
    PICTURE
    "void main() {\n"
    "  vec3 seen, shines;\n"
    "  picture(seen, shines);\n"
    "  color = vec4(shines, 1.0);\n"
    "}\n";

static const char *const plain_source =
    PICTURE
    "void main() {\n"
    "  vec3 seen, shines;\n"
    "  picture(seen, shines);\n"
    "  color = vec4(linear(seen), 1.0);\n"
    "}\n";

/* Blur in one direction. */
static const char *const smear_source =
    SHADER
    "in vec2 at;\n"
    "out vec4 color;\n"
    "uniform sampler2D from;\n"
    "uniform vec2 along;\n"                            /* one pixel in that direction */
    "uniform float width;\n"                           /* the standard deviation, in pixels */
    "void main() {\n"
    "  vec3 sum = texture(from, at).rgb;\n"
    "  float all = 1.0;\n"
    "  for (float i = 1.0; i <= ceil(width * 2.5); i++) {\n"
    "    float part = exp(-0.5 * i * i / (width * width));\n"
    "    sum += (texture(from, at + along * i).rgb + texture(from, at - along * i).rgb) * part;\n"
    "    all += 2.0 * part;\n"
    "  }\n"
    "  color = vec4(sum / all, 1.0);\n"
    "}\n";

/* To half the size: 13 places around the middle, so that a thin ray that moves doesn't flicker. */
static const char *const shrink_source =
    SHADER
    "in vec2 at;\n"
    "out vec4 color;\n"
    "uniform sampler2D from;\n"
    "uniform vec2 pixel;\n"                             /* the size of one of `from` */
    "vec3 s(float x, float y) { return texture(from, at + vec2(x, y) * pixel).rgb; }\n"
    "void main() {\n"
    "  vec3 c = s(0, 0) * 0.125;\n"
    "  c += (s(-1, -1) + s(1, -1) + s(-1, 1) + s(1, 1)) * 0.125;\n"
    "  c += (s(-2, 0) + s(2, 0) + s(0, -2) + s(0, 2)) * 0.0625;\n"
    "  c += (s(-2, -2) + s(2, -2) + s(-2, 2) + s(2, 2)) * 0.03125;\n"
    "  color = vec4(c, 1.0);\n"
    "}\n";

/* To twice the size, softly. */
static const char *const grow_source =
    SHADER
    "in vec2 at;\n"
    "out vec4 color;\n"
    "uniform sampler2D from;\n"
    "uniform vec2 pixel;\n"
    "vec3 s(float x, float y) { return texture(from, at + vec2(x, y) * pixel).rgb; }\n"
    "void main() {\n"
    "  vec3 c = s(0, 0) * 4.0 + (s(-1, 0) + s(1, 0) + s(0, -1) + s(0, 1)) * 2.0 + s(-1, -1) + s(1, -1) + s(-1, 1) + s(1, 1);\n"
    "  color = vec4(c / 16.0, 1.0);\n"
    "}\n";

static const char *const show_source =
    PICTURE
    "uniform sampler2D halo, blurred;\n"
    "uniform float halo_strength, core_strength, blur;\n"
    "vec3 encoded(vec3 c) { return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }\n"
    "void main() {\n"
    "  vec3 seen, shines;\n"
    "  picture(seen, shines);\n"
    "  vec3 added = texture(halo, at).rgb * halo_strength + shines * core_strength;\n"
    "  if (blur == 0.0 && max(added.r, max(added.g, added.b)) < 0.00002) { color = vec4(seen, 1.0); return; }\n"
    "  float bright = max(added.r, max(added.g, added.b));\n"       /* very bright light looks white, whatever its colour */
    "  added += vec3(max(bright - 1.0, 0.0) * 0.25);\n"
    "  vec3 below = linear(seen);\n"
    "  if (blur > 0.0) below = mix(below, texture(blurred, at).rgb, blur);\n"
    "  vec3 c = encoded(1.0 - (1.0 - below) * exp(-added));\n"
    "  float noise = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5;\n"
    "  color = vec4(c + noise / 255.0, 1.0);\n"         /* no steps in the faint part */
    "}\n";

static void use(GLuint program, int unit, const char *name, GLuint texture) {
    glActiveTexture(GL_TEXTURE0 + (GLenum)unit);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(program, name), unit);
}

static void use_picture(GLuint program, const struct bloom_picture *p) {
    glUseProgram(program);
    use(program, 2, "layer_light", p->layer_light);
    use(program, 1, "layer", p->layer);
    use(program, 0, "frame", p->frame);
    glUniform2f(glGetUniformLocation(program, "scale"), p->scale_x, p->scale_y);
    glUniform1i(glGetUniformLocation(program, "layered"), p->layered);
}

/* Draw the picture of size `from` into the one of size `to`. */
static void resize(GLuint program, int from, int to) {
    glBindFramebuffer(GL_FRAMEBUFFER, targets[to]);
    glViewport(0, 0, WIDTH >> to, HEIGHT >> to);
    glUseProgram(program);
    use(program, 0, "from", textures[from]);
    glUniform2f(glGetUniformLocation(program, "pixel"), 1.0f / (float)(WIDTH >> from), 1.0f / (float)(HEIGHT >> from));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

static bool make_target(GLuint texture, GLuint target, int width, int height) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, target);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

/* Returns whether this computer can do it. Needs the OpenGL context. */
bool bloom_start(void) {
    light = gl_program(vertex, light_source);
    shrink = gl_program(vertex, shrink_source);
    grow = gl_program(vertex, grow_source);
    show = gl_program(vertex, show_source);
    plain = gl_program(vertex, plain_source);
    smear = gl_program(vertex, smear_source);
    glGenTextures(2, blurred);
    glGenFramebuffers(2, blur_targets);
    glGenTextures(SIZES, textures);
    glGenFramebuffers(SIZES, targets);
    ready = true;
    for (int i = 0; i < SIZES; i++) ready &= make_target(textures[i], targets[i], WIDTH >> i, HEIGHT >> i);
    for (int i = 0; i < 2; i++) ready &= make_target(blurred[i], blur_targets[i], WIDTH, HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!ready) logmsg("no halos: this graphics driver can't draw into floating point textures");
    return ready;
}

/* Put the blurred picture into blurred[0]. */
static void blur_picture(const struct bloom_picture *p, float deviation) {
    glViewport(0, 0, WIDTH, HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, blur_targets[0]);
    use_picture(plain, p);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glUseProgram(smear);
    glUniform1f(glGetUniformLocation(smear, "width"), deviation);
    for (int i = 0; i < 2; i++) {                       /* across, and then down */
        glBindFramebuffer(GL_FRAMEBUFFER, blur_targets[!i]);
        use(smear, 0, "from", blurred[i]);
        glUniform2f(glGetUniformLocation(smear, "along"), i ? 0 : 1.0f / WIDTH, i ? 1.0f / HEIGHT : 0);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
}

/* Draw the picture with its halos at (x, y) of the framebuffer `target` (0 = the window), from the bottom left, blurred by 0..1. Without bloom_start nothing
   is drawn. */
void bloom_draw(const struct bloom_picture *p, unsigned level, double blur, GLuint target, int x, int y, int width, int height) {
    const float WIDEST = 12;                            /* the standard deviation, of 640 pixels */
    static const float parts[SIZES] = {0.15f, 0.45f, 0.6f, 0.7f, 0.75f, 0.6f};      /* of each size in the halo */
    static const float strengths[GLOW_LEVELS] = {0, 0.5f, 1, 1.8f};
    if (!ready) return;
    glBindFramebuffer(GL_FRAMEBUFFER, targets[0]);
    glViewport(0, 0, WIDTH, HEIGHT);
    use_picture(light, p);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    for (int i = 1; i < SIZES; i++) resize(shrink, i - 1, i);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_CONSTANT_ALPHA);
    for (int i = SIZES - 1; i > 0; i--) {               /* each size becomes its part plus the smaller ones */
        glBlendColor(0, 0, 0, parts[i - 1]);
        resize(grow, i, i - 1);
    }
    glDisable(GL_BLEND);
    if (blur > 0) blur_picture(p, 1 + (WIDEST - 1) * (float)blur);

    glBindFramebuffer(GL_FRAMEBUFFER, target);
    glViewport(x, y, width, height);
    use_picture(show, p);
    use(show, 3, "halo", textures[0]);
    use(show, 4, "blurred", blurred[0]);
    float seen = (float)blur * 3;                       /* it soon hides the sharp one, and then gets wider */
    glUniform1f(glGetUniformLocation(show, "blur"), seen > 1 ? 1 : seen);
    glUniform1f(glGetUniformLocation(show, "halo_strength"), strengths[level < GLOW_LEVELS ? level : GLOW_HIGH]);
    glUniform1f(glGetUniformLocation(show, "core_strength"), 0.5f * strengths[level < GLOW_LEVELS ? level : GLOW_HIGH] * (seen > 1 ? 0 : 1 - seen));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glActiveTexture(GL_TEXTURE0);
}
