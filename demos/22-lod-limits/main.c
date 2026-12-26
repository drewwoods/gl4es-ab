/* 22-lod-limits: GL_TEXTURE_MIN_LOD and GL_TEXTURE_MAX_LOD.
 *
 * They limit which mipmap levels a texture is drawn with. gl4es stored both
 * but never told the driver, so on A they do nothing. Each panel is plain
 * OpenGL between a "test:" comment and "end test"; build.sh shows those blocks
 * on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#ifndef GL_COMBINE
#define GL_COMBINE 0x8570
#define GL_COMBINE_RGB 0x8571
#define GL_SOURCE0_RGB 0x8580
#define GL_SOURCE1_RGB 0x8581
#endif
#ifndef GL_DOT3_RGB
#define GL_DOT3_RGB 0x86AE
#endif

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 128  /* texture size */

/* One texture per setting: a parameter that changes while its texture stays
 * bound doesn't reach the driver on either side (PR25, demo 25). */
static GLuint picture[6], card[5], atlas, bricks[2];

static GLubyte byte(float v)
{
    return (GLubyte)(255 * (v < 0 ? 0 : v > 1 ? 1 : v) + 0.5f);
}

static float smooth(float a, float b, float v)
{
    v = (v - a) / (b - a);
    v = v < 0 ? 0 : v > 1 ? 1 : v;
    return v * v * (3 - 2 * v);
}

/* A repeatable random number from 0 to 1 for (i, j). */
static float noise(int i, int j)
{
    unsigned h = (unsigned)i * 374761393u + (unsigned)j * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535;
}

/* The pictures: colors at (x, y), 0 to 1, y upwards. */
static void sunset(float x, float y, float c[3])
{
    float hill = 0.30f + 0.09f * sinf(9 * x) + 0.05f * sinf(23 * x + 1), sun = hypotf(x - 0.62f, y - 0.52f);
    float disc = smooth(0.17f, 0.15f, sun);
    c[0] = 0.95f - 0.55f * y, c[1] = 0.50f - 0.28f * y, c[2] = 0.28f + 0.30f * y;
    c[0] += disc * (1.00f - c[0]), c[1] += disc * (0.90f - c[1]), c[2] += disc * (0.45f - c[2]);
    if (y < hill)
        c[0] = 0.10f, c[1] = 0.10f + 0.25f * y, c[2] = 0.22f;
}

/* A playing card's ace of hearts. */
static void ace(float x, float y, float c[3])
{
    float u = 2.7f * (x - 0.5f), v = 2.7f * (y - 0.5f) + 0.1f, a = u * u + v * v - 0.45f;
    int heart = a * a * a < u * u * v * v * v, edge = fminf(fminf(x, 1 - x), fminf(y, 1 - y)) < 0.045f;
    int diamonds = ((int)floorf(8 * x + 8 * y) + (int)floorf(8 * x - 8 * y + 16)) & 1;
    c[0] = 0.96f, c[1] = c[2] = diamonds ? 0.93f : 0.84f;
    if (heart)
        c[0] = 0.82f, c[1] = 0.06f, c[2] = 0.12f;
    if (edge)
        c[0] = 0.15f, c[1] = 0.20f, c[2] = 0.45f;
}

/* Four materials in one texture: grass, asphalt, brick, and an unused pink. */
static void materials(float x, float y, float c[3])
{
    int i = (int)(x * N), j = (int)(y * N), kind = (x > 0.5f) + 2 * (y > 0.5f);
    static const float base[4][3] = {{0.25f, 0.52f, 0.16f}, {0.32f, 0.32f, 0.35f}, {0.62f, 0.27f, 0.18f}, {1, 0.1f, 0.8f}};
    float grain = 0.78f + 0.44f * noise(i, j);
    int row = (j % (N / 2)) / 16, mortar = j % 16 < 2 || (i + 16 * (row & 1)) % 32 < 2;
    for (int k = 0; k < 3; k++)
        c[k] = kind == 2 && mortar ? 0.72f : base[kind][k] * grain;
}

/* Height of a brick wall, repeating at 1. */
static float wall(float x, float y)
{
    float row = floorf(y * 8), fx = x * 4 + 0.5f * fmodf(row + 8, 2), fy = y * 8 - row;
    fx -= floorf(fx);
    float edge = fminf(2 * fminf(fx, 1 - fx), fminf(fy, 1 - fy));
    return 0.030f * smooth(0.04f, 0.22f, edge);
}

/* Its normals, for GL_DOT3_RGB: -1 to 1 stored as 0 to 1. */
static void wall_normals(float x, float y, float c[3])
{
    float d = 0.5f / N, nx = (wall(x - d, y) - wall(x + d, y)) * N, ny = (wall(x, y - d) - wall(x, y + d)) * N;
    float len = sqrtf(nx * nx + ny * ny + 1);
    c[0] = 0.5f + 0.5f * nx / len, c[1] = 0.5f + 0.5f * ny / len, c[2] = 0.5f + 0.5f / len;
}

static GLuint mipmapped(void (*color)(float, float, float[3]), GLenum min_filter)
{
    GLubyte *img = malloc(3 * N * N);
    GLuint name;
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++) {
            float c[3];
            color((i + 0.5f) / N, (j + 0.5f) / N, c);
            for (int k = 0; k < 3; k++)
                img[3 * (j * N + i) + k] = byte(c[k]);
        }
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, N, N, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
    free(img);
    return name;
}

void demo_init(void)
{
    for (int i = 0; i < 6; i++)
        picture[i] = mipmapped(sunset, GL_NEAREST_MIPMAP_NEAREST);
    for (int i = 0; i < 5; i++)
        card[i] = mipmapped(ace, GL_LINEAR_MIPMAP_LINEAR);
    atlas = mipmapped(materials, GL_LINEAR_MIPMAP_LINEAR);
    for (int i = 0; i < 2; i++)
        bricks[i] = mipmapped(wall_normals, GL_LINEAR_MIPMAP_LINEAR);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: flat, in its
 * own pixels, or with a view into it. */
static void flat_panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, PW, 0, PH, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void deep_panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.5f * PW / PH, 0.5f * PW / PH, -0.5f, 0.5f, 1, 200);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void quad(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0), glVertex2f(x, y);
    glTexCoord2f(1, 0), glVertex2f(x + w, y);
    glTexCoord2f(1, 1), glVertex2f(x + w, y + h);
    glTexCoord2f(0, 1), glVertex2f(x, y + h);
    glEnd();
}

/* The atlas repeats a material by drawing it once per square meter. Its texture
 * coordinates stay half a texel of level 3 inside its quarter. */
static void squares(int material, const float from[3], const float du[3], const float dv[3], int nu, int nv)
{
    const float in = 4.0f / N, s = 0.5f * (material % 2) + in, t = 0.5f * (material / 2) + in, size = 0.5f - 2 * in;
    glBegin(GL_QUADS);
    for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++)
            for (int c = 0; c < 4; c++) {
                int a = c == 1 || c == 2, b = c > 1;
                glTexCoord2f(s + a * size, t + b * size);
                glVertex3f(from[0] + (i + a) * du[0] + (j + b) * dv[0], from[1] + (i + a) * du[1] + (j + b) * dv[1],
                           from[2] + (i + a) * du[2] + (j + b) * dv[2]);
            }
    glEnd();
}

void demo_draw(double t)
{
    float phase = (float)t * 6.2831853f / 10;
    GLfloat low, high;
    GLubyte px[4];
    int ok[4];

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);

    /* test: LEVELS 0 TO 5
     * One picture six times. Both limits are set to 0, 1, 2 and so on, so each
     * shows one level: 128 texels wide, then 64, 32, 16, 8 and 4. On A all
     * six are sharp. */
    flat_panel(0);
    for (int level = 0; level < 6; level++) {
        glBindTexture(GL_TEXTURE_2D, picture[level]); /* GL_NEAREST_MIPMAP_NEAREST */
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, (GLfloat)level);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, (GLfloat)level);
        quad(12 + 74.0f * (level % 3), level < 3 ? 104 : 32, 68, 68);
    }
    /* end test */
    /* The last picture has 4 x 4 blocks of 17 pixels: two neighbors match. */
    glReadPixels(12 + 148 + 36, PH + 32 + 20, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    {
        GLubyte next[4];
        glReadPixels(12 + 148 + 48, PH + 32 + 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, next);
        ok[0] = abs(px[0] - next[0]) + abs(px[1] - next[1]) + abs(px[2] - next[2]) == 0;
    }

    /* test: MIN LOD, FOCUS
     * A row of cards and a camera that focuses on one after the other. The
     * farther a card is from the focus, the higher its GL_TEXTURE_MIN_LOD, and
     * the more it blurs. On A every card is always sharp. */
    deep_panel(1);
    glTranslatef(0, 0.05f, -3.1f);
    glEnable(GL_DEPTH_TEST);
    for (int i = 0; i < 5; i++) {
        float focus = 2 - 2.2f * cosf(phase), blur = 2.4f * fabsf(i - focus);
        glBindTexture(GL_TEXTURE_2D, card[i]);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, blur < 5 ? blur : 5);
        glPushMatrix();
        glTranslatef(-1.05f + 0.78f * i, 0, 0.25f - 0.80f * i);
        glRotatef(24, 0, 1, 0);
        quad(-0.45f, -0.6f, 0.9f, 1.2f);
        glPopMatrix();
    }
    glDisable(GL_DEPTH_TEST);
    /* end test */

    /* test: MAX LOD, ATLAS
     * Grass, road and wall share one texture, an atlas. Its smallest levels mix
     * the four quarters, one of them an unused pink. GL_TEXTURE_MAX_LOD = 3
     * keeps them out. On A the road turns pink in the distance. */
    deep_panel(2);
    {
        static const float x[3] = {1, 0, 0}, y[3] = {0, 1, 0}, z[3] = {0, 0, -1};
        float drive = (float)fmod(t * 3, 1);
        const float left[3] = {-11, -1.1f, drive}, road[3] = {-2, -1.1f, drive}, right[3] = {2, -1.1f, drive};
        const float wall_l[3] = {-6, -1.1f, drive}, wall_r[3] = {6, -1.1f, drive};
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.55f, 0.72f, 0.90f);
        glBegin(GL_QUADS);
        glVertex3f(-150, -9, -150), glVertex3f(150, -9, -150), glVertex3f(150, 90, -150), glVertex3f(-150, 90, -150);
        glEnd();
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, atlas);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, 3);
        squares(0, left, x, z, 9, 60);
        squares(1, road, x, z, 4, 60);
        squares(0, right, x, z, 9, 60);
        squares(2, wall_l, z, y, 60, 2);
        squares(2, wall_r, z, y, 60, 2);
    }
    /* end test */
    /* The far road: gray. */
    glReadPixels(PW / 2, PH / 2 - 5, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    ok[2] = abs(px[0] - px[1]) < 25;

    /* test: RELIEF OFF
     * A wall lit through a normal map with GL_DOT3_RGB, by a circling lamp.
     * For the right half, GL_TEXTURE_MIN_LOD = 7 leaves only the smallest level,
     * the mean normal, which turns the relief off. On A both halves keep it. */
    flat_panel(3);
    {
        float lx = 0.75f * cosf(phase * 2), ly = 0.75f * sinf(phase * 2), len = sqrtf(lx * lx + ly * ly + 0.4f);
        glColor3f(0.5f + 0.5f * lx / len, 0.5f + 0.5f * ly / len, 0.5f + 0.5f * 0.6325f / len);
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_DOT3_RGB);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_PRIMARY_COLOR);
    glBindTexture(GL_TEXTURE_2D, bricks[0]); /* GL_TEXTURE_MIN_LOD = -1000, the default */
    quad(12, 32, 104, 140);
    glBindTexture(GL_TEXTURE_2D, bricks[1]);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, 7);
    quad(124, 32, 104, 140);
    /* end test */
    {
        GLubyte column[60][4];
        int lo = 255, hi = 0;
        glReadPixels(PW + 176, 60, 1, 60, GL_RGBA, GL_UNSIGNED_BYTE, column);
        for (int i = 0; i < 60; i++) {
            lo = column[i][0] < lo ? column[i][0] : lo;
            hi = column[i][0] > hi ? column[i][0] : hi;
        }
        ok[3] = hi - lo < 3;
    }
    glBindTexture(GL_TEXTURE_2D, atlas);
    glGetTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, &low);
    glGetTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, &high);
    ok[1] = low == -1000 && high == 3;

    glDisable(GL_TEXTURE_2D);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.85f, 0.85f, 0.90f);
    ab_label(12, PH + 8, "LEVELS 0 TO 5");
    ab_label(PW + 12, PH + 8, "MIN LOD, FOCUS");
    ab_label(12, 8, "MAX LOD, ATLAS");
    ab_label(PW + 12, 8, "RELIEF ON, OFF");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("limits read back %d, limits used: levels %d, atlas %d, relief %d (should be 1, 1 1 1)", ok[1], ok[0], ok[2], ok[3]);
}
