/* 23-mipmap-rounding: mipmaps that got darker level by level.
 *
 * With GL_GENERATE_MIPMAP gl4es makes the levels itself, averaging 2 x 2
 * pixels. A cut off the fraction of each average, so every level came out a
 * little darker than the one before, most of all with few bits per color. B
 * rounds. Each panel is plain OpenGL between a "test:" comment and "end test";
 * build.sh shows those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#ifndef GL_COMBINE
#define GL_COMBINE 0x8570
#define GL_COMBINE_RGB 0x8571
#define GL_RGB_SCALE 0x8573
#define GL_CONSTANT 0x8576
#define GL_PREVIOUS 0x8578
#define GL_SOURCE0_RGB 0x8580
#define GL_SOURCE1_RGB 0x8581
#endif
#ifndef GL_SUBTRACT
#define GL_SUBTRACT 0x84E7
#endif

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 256  /* texture size: 9 levels */
#define LEVELS 8 /* in the chart: 256 x 256 to 2 x 2 */

static GLuint tiles, tunnel, gravel, grain[3];

/* A repeatable random number from 0 to 1 for (i, j). */
static float noise(int i, int j)
{
    unsigned h = (unsigned)i * 374761393u + (unsigned)j * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535;
}

/* v from 0 to 1 as a whole number up to max. The noise decides between the two
 * nearest, so that a flat color keeps its mean. */
static unsigned dither(float v, int max, int i, int j)
{
    int n = (int)(v * max + noise(i, j));
    return (unsigned)(n < 0 ? 0 : n > max ? max : n);
}

static GLuint mipmapped(GLenum internal, int size, GLenum format, GLenum type, const void *img)
{
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); /* 4 adds stripes on both sides (PR24, demo 24) */
    glTexImage2D(GL_TEXTURE_2D, 0, internal, size, size, 0, format, type, img);
    return name;
}

void demo_init(void)
{
    GLushort *img = malloc(N * N * sizeof *img);
    GLubyte *gray = malloc(N * N);

    /* Checkered floor tiles in cream and terracotta, 4 bits per color. */
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++) {
            int dark = ((i / 64) + (j / 64)) & 1, joint = i % 64 < 3 || j % 64 < 3;
            float c[3] = {dark ? 0.70f : 0.90f, dark ? 0.38f : 0.80f, dark ? 0.26f : 0.62f};
            unsigned v = 0;
            for (int k = 0; k < 3; k++)
                v = v << 4 | dither(joint ? 0.45f : c[k], 15, i + 300 * k, j);
            img[j * N + i] = (GLushort)(v << 4 | 15);
        }
    tiles = mipmapped(GL_RGBA, N, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, img);

    /* Light gray tunnel tiles, 5, 6 and 5 bits: green has one bit more, so
     * it loses half as much as red and blue. */
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++) {
            float c = i % 32 < 2 || j % 32 < 2 ? 0.38f : 0.66f + 0.10f * noise(i / 32, j / 32 + 99);
            img[j * N + i] = (GLushort)(dither(c, 31, i, j) << 11 | dither(c, 63, i + 300, j) << 5 | dither(c, 31, i + 600, j));
        }
    tunnel = mipmapped(GL_RGB, N, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, img);

    /* Faint noise around 127.5. */
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++)
            gray[j * N + i] = (GLubyte)(120 + (int)(16 * noise(i, j)));
    gravel = mipmapped(GL_LUMINANCE, N, GL_LUMINANCE, GL_UNSIGNED_BYTE, gray);

    /* Even noise from dark to light, and the faint one again, for the chart. */
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++)
            img[j * N + i] = (GLushort)((int)(16 * noise(i, j)) << 12 | (int)(16 * noise(i + 300, j)) << 8 | (int)(16 * noise(i + 600, j)) << 4 | 15);
    grain[0] = mipmapped(GL_RGBA, N, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, img);
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++)
            img[j * N + i] = (GLushort)((int)(32 * noise(i, j)) << 11 | (int)(64 * noise(i + 300, j)) << 5 | (int)(32 * noise(i + 600, j)));
    grain[1] = mipmapped(GL_RGB, N, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, img);
    grain[2] = mipmapped(GL_LUMINANCE, N, GL_LUMINANCE, GL_UNSIGNED_BYTE, gray);
    for (int k = 0; k < 3; k++) {
        glBindTexture(GL_TEXTURE_2D, grain[k]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
    }
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gravel);
    glActiveTexture(GL_TEXTURE0);
    free(img);
    free(gray);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its viewport,
 * and a view into it. */
static void panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.5f * PW / PH, 0.5f * PW / PH, -0.5f, 0.5f, 1, 300);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* A floor that ends at 160, with `repeat` units per copy of the texture and
 * offset by `moved` units. Unit 1 gets the same coordinates. */
static void ground(float repeat, float moved)
{
    static const float corner[4][2] = {{-120, -1}, {120, -1}, {120, -160}, {-120, -160}};
    glBegin(GL_QUADS);
    for (int c = 0; c < 4; c++) {
        glTexCoord2f(corner[c][0] / repeat, (moved - corner[c][1]) / repeat);
        glMultiTexCoord2f(GL_TEXTURE1, corner[c][0] / repeat, (moved - corner[c][1]) / repeat);
        glVertex3f(corner[c][0], -1.4f, corner[c][1]);
    }
    glEnd();
}

/* Scale the texture on unit 0 up around the middle gray, or stop that:
 * 16 * texture - 7.5 in two steps of 4 * (x - constant). Unit 1 has a texture of
 * its own only because it needs one to be on; its color isn't used. */
static void sixteen_times(int on)
{
    static const GLfloat less[2][4] = {{0.44f, 0.44f, 0.44f, 0}, {0.085f, 0.115f, 0.15f, 0}};
    for (int unit = 1; unit >= 0; unit--) {
        glActiveTexture(GL_TEXTURE0 + unit);
        if (unit)
            on ? glEnable(GL_TEXTURE_2D) : glDisable(GL_TEXTURE_2D);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, on ? GL_COMBINE : GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_SUBTRACT);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, unit ? GL_PREVIOUS : GL_TEXTURE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_CONSTANT);
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, less[unit]);
        glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, on ? 4 : 1);
    }
}

/* The mean color of a row of panel p, `up` pixels above its lower edge. */
static void row(int p, int up, float mean[3])
{
    static GLubyte px[PW][4];
    glReadPixels((p % 2) * PW, (p < 2) * PH + up, PW, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int k = 0; k < 3; k++) {
        mean[k] = 0;
        for (int i = 20; i < PW - 20; i++)
            mean[k] += px[i][k] / (float)(PW - 40);
    }
}

void demo_draw(double t)
{
    float near[3], far[3], lost[2], middle, fall[3];

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);

    /* test: 4 BITS PER COLOR
     * A tiled floor to the horizon, as GL_UNSIGNED_SHORT_4_4_4_4. Far away you
     * see the small levels. On A they get darker and darker; on B the floor
     * keeps its color. */
    panel(0);
    glBindTexture(GL_TEXTURE_2D, tiles);
    ground(4, (float)fmod(t * 2, 4));
    /* end test */
    row(0, 30, near);
    row(0, 81, far);
    lost[0] = (near[0] + near[1] + near[2] - far[0] - far[1] - far[2]) / 3;

    /* test: 5, 6, 5 BITS
     * A gray tunnel, as GL_UNSIGNED_SHORT_5_6_5. Red and blue lose more per
     * level than green: they have a bit less, and A reads a full 31 as 62/63.
     * So on A the far end is dark and green. */
    panel(1);
    glBindTexture(GL_TEXTURE_2D, tunnel);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 64; i++) {
        float a = i * 6.2831853f / 64, u = i / 64.0f * 3, v = (float)fmod(t * 0.5, 1);
        glTexCoord2f(u, v), glVertex3f(1.9f * sinf(a), 1.9f * cosf(a), -1);
        glTexCoord2f(u, v + 36), glVertex3f(1.9f * sinf(a), 1.9f * cosf(a), -145);
    }
    glEnd();
    /* end test */
    {
        GLubyte px[4];
        glReadPixels(PW + PW / 2 + 6, PH + PH / 2 + 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        lost[1] = px[1] - (px[0] + px[2]) / 2.0f;
    }

    /* test: 8 BITS, 16 TIMES
     * Faint 8 bit noise around the middle gray, scaled up 16 times by two
     * texture units: a rough ground. 8 bits lose little per level, but that
     * gets scaled up too: on A the ground darkens in bands. */
    panel(2);
    sixteen_times(1);
    glBindTexture(GL_TEXTURE_2D, gravel);
    ground(7, (float)fmod(t * 1.4, 7));
    sixteen_times(0);
    glDisable(GL_TEXTURE_2D);
    /* end test */
    row(2, 20, near);
    row(2, 81, far);
    middle = near[1] - far[1];

    /* test: LEVEL BY LEVEL
     * Even noise with 4, 5 and 8 bits per color, one level per square, from the
     * full 256 x 256 on the left to 2 x 2 on the right. The mean should stay
     * the same, and only the noise fade. On A the rows get darker. The last row
     * is scaled up 16 times like the ground. */
    glViewport(PW, 0, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, PW, 0, PH, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    for (int kind = 0; kind < 3; kind++) {
        if (kind == 2)
            sixteen_times(1);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, grain[kind]); /* GL_NEAREST_MIPMAP_NEAREST */
        glBegin(GL_QUADS);
        for (int level = 0; level < LEVELS; level++) {
            float x = 16 + 26.0f * level, y = 116 - 40.0f * kind, size = 26.0f * (1 << level) / N;
            for (int c = 0; c < 4; c++) {
                int right = c == 1 || c == 2, up = c > 1;
                glMultiTexCoord2f(GL_TEXTURE0, right * size, up * size);
                glMultiTexCoord2f(GL_TEXTURE1, right * size, up * size);
                glVertex2f(x + 26 * right, y + 26 * up);
            }
        }
        glEnd();
        if (kind == 2)
            sixteen_times(0);
        glDisable(GL_TEXTURE_2D);
    }
    /* end test */
    for (int kind = 0; kind < 3; kind++) {
        static GLubyte px[24][24][4];
        for (int last = 0; last < 2; last++) {
            float sum = 0;
            glReadPixels(PW + 17 + last * 26 * (LEVELS - 1), 117 - 40 * kind, 24, 24, GL_RGBA, GL_UNSIGNED_BYTE, px);
            for (int i = 0; i < 24 * 24; i++)
                sum += (px[i / 24][i % 24][0] + px[i / 24][i % 24][1] + px[i / 24][i % 24][2]) / (3.0f * 24 * 24);
            fall[kind] = last ? fall[kind] - sum : sum;
        }
    }

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.85f, 0.85f, 0.90f);
    ab_label(8, AB_H - 22, "4 BITS PER COLOR");
    ab_label(8, PH - 22, "8 BITS, 16 TIMES");
    ab_label(PW + 8, PH - 22, "LEVEL BY LEVEL");
    glColor3f(0.10f, 0.10f, 0.12f);
    ab_label(PW + 8, AB_H - 22, "5, 6, 5 BITS");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("darker far away: floor %.0f, ground %.0f, of 255; tunnel greener by %.0f; chart, first to last level: %.0f %.0f %.0f (should be about 0)",
              lost[0], middle, lost[1], fall[0], fall[1], fall[2]);
}
