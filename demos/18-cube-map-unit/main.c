/* 18-cube-map-unit: cube maps bound while another texture unit was last used.
 *
 * Every planet has a surface, a cube map on unit 0, and something over it on
 * unit 1. Drawing one leaves the driver on unit 1. gl4es only records
 * glActiveTexture, so on A the next planet's cube map is bound to unit 1
 * too, and unit 0 keeps the first planet's surface. Each panel is plain
 * OpenGL between a "test:" comment and "end test"; build.sh shows those
 * blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define CUBE 32   /* cube map face size */
#define CLOUDS 64 /* cloud texture size */

static GLuint surface[3], clouds[3], city;

static GLubyte byte(float v)
{
    return (GLubyte)(255 * (v < 0 ? 0 : v > 1 ? 1 : v) + 0.5f);
}

/* 0 below a, 1 above b, smooth between them. */
static float ramp(float a, float b, float v)
{
    v = (v - a) / (b - a);
    v = v < 0 ? 0 : v > 1 ? 1 : v;
    return v * v * (3 - 2 * v);
}

/* The color of cube map m in direction d: planet 0 is green land and dark
 * seas, 1 red desert, 2 blue bands, and 3 the lights of cities, on black. */
static void color(int m, const float d[3], GLubyte *out)
{
    float x = d[0], y = d[1], z = d[2];
    float bumps = sinf(4 * x + 2 * y) + sinf(5 * y - 3 * z + 1) + sinf(4.5f * z + 2 * x + 2);
    float c[3];
    if (m == 0) {
        float land = ramp(-0.3f, 0.5f, bumps), ice = ramp(0.75f, 0.93f, fabsf(y));
        c[0] = 0.03f + 0.27f * land + ice;
        c[1] = 0.32f + 0.40f * land + ice;
        c[2] = 0.29f - 0.09f * land + ice;
    } else if (m == 1) {
        float dust = ramp(-1.5f, 1.8f, bumps);
        c[0] = 0.55f + 0.40f * dust;
        c[1] = 0.18f + 0.30f * dust;
        c[2] = 0.10f + 0.12f * dust;
    } else if (m == 2) {
        float band = 0.5f + 0.5f * sinf(11 * y + 0.5f * sinf(3 * x) + 0.5f * sinf(3 * z));
        c[0] = 0.12f + 0.40f * band;
        c[1] = 0.25f + 0.45f * band;
        c[2] = 0.75f + 0.20f * band;
    } else {
        float lights = ramp(0.25f, 0.70f, sinf(11 * x + 1) * sinf(11 * y) * sinf(11 * z + 2));
        c[0] = 0.90f * lights;
        c[1] = 0.45f * lights;
        c[2] = 0;
    }
    for (int i = 0; i < 3; i++)
        out[i] = byte(c[i]);
    out[3] = 255;
}

/* Cube map m, with all its smaller levels. GL_LINEAR doesn't use them, but
 * gl4es doesn't always pass a cube map's filter on to the driver, before or
 * after this patch, and without them the driver's default filter would find
 * the texture incomplete and draw it black (see README.md). */
static GLuint cube_map(int m)
{
    GLubyte *img = malloc(4 * CUBE * CUBE);
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_CUBE_MAP, name);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    for (int face = 0; face < 6; face++)
        for (int level = 0, n = CUBE; n > 0; level++, n /= 2) {
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) {
                    float s = (2 * i + 1.0f) / n - 1, t = (2 * j + 1.0f) / n - 1;
                    float len = sqrtf(1 + s * s + t * t);
                    float d[6][3] = {{1, -t, -s}, {-1, -t, s}, {s, 1, t},
                                     {s, -1, -t}, {s, -t, 1}, {-s, -t, -1}};
                    for (int k = 0; k < 3; k++)
                        d[face][k] /= len;
                    color(m, d[face], img + 4 * (j * n + i));
                }
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGBA, n, n, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, img);
        }
    free(img);
    return name;
}

/* The shadows of planet m's clouds, a gray 2D texture that repeats around it. */
static GLuint cloud_shadows(int m)
{
    static const float around[3] = {2, 1, 3}, down[3] = {3, 5, 2};
    GLubyte *img = malloc(4 * CLOUDS * CLOUDS);
    GLuint name;
    for (int j = 0; j < CLOUDS; j++)
        for (int i = 0; i < CLOUDS; i++) {
            float u = 6.2831853f * i / CLOUDS, v = 6.2831853f * j / CLOUDS;
            float c = sinf(around[m] * u + 2 * sinf(v)) * sinf(down[m] * v + sinf(u));
            GLubyte gray = byte(1 - 0.55f * ramp(0.1f, 0.6f, c));
            GLubyte *p = img + 4 * (j * CLOUDS + i);
            p[0] = p[1] = p[2] = gray;
            p[3] = 255;
        }
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CLOUDS, CLOUDS, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
    free(img);
    return name;
}

void demo_init(void)
{
    for (int m = 0; m < 3; m++) {
        surface[m] = cube_map(m);
        clouds[m] = cloud_shadows(m);
    }
    city = cube_map(3);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its
 * viewport, and a view of a unit sphere, turned by turn degrees. */
static void panel(int p, float turn)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.3f * PW / PH, 0.3f * PW / PH, -0.3f, 0.3f, 1, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, 0, -4.4f);
    glRotatef(23, 1, 0, 0.4f);
    glRotatef(turn, 0, 1, 0);
}

/* A unit sphere: on both units, a cube map's coordinates (the direction from
 * the center), or for a 2D texture on unit 1, once around and once down. */
static void sphere(int unit1_2d)
{
    for (int j = 0; j < 20; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 40; i++)
            for (int k = 1; k >= 0; k--) {
                float a = 6.2831853f * i / 40, b = 3.1415927f * (j + k) / 20;
                float x = sinf(b) * sinf(a), y = cosf(b), z = sinf(b) * cosf(a);
                glMultiTexCoord3f(GL_TEXTURE0, x, y, z);
                if (unit1_2d)
                    glMultiTexCoord2f(GL_TEXTURE1, i / 40.0f, (j + k) / 20.0f);
                else
                    glMultiTexCoord3f(GL_TEXTURE1, x, y, z);
                glVertex3f(x, y, z);
            }
        glEnd();
    }
}

/* Which planet's surface the pixel in the middle of a panel shows, by its
 * strongest color: 0 green, 1 red, 2 blue. */
static int seen(int p)
{
    GLubyte c[4] = {0};
    glReadPixels((p % 2) * PW + PW / 2, (p < 2) * PH + PH / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, c);
    return c[0] > c[1] && c[0] > c[2] ? 1 : c[2] > c[1] ? 2 : 0;
}

void demo_draw(double t)
{
    float turn = (float)fmod(t * 18, 360);

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glColor3f(1, 1, 1);

    /* test: PLANET 0, 1, 2
     * Three planets, each with its own surface, a cube map on unit 0, and its
     * own cloud shadows, a 2D texture on unit 1 that darkens it. Green, red
     * and blue. On A the clouds change but the surface doesn't: all three
     * are planet 0. */
    for (int m = 0; m < 3; m++) {
        panel(m, turn);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, surface[m]);
        glEnable(GL_TEXTURE_CUBE_MAP);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, clouds[m]);
        glEnable(GL_TEXTURE_2D);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        sphere(1);
        glDisable(GL_TEXTURE_2D);
    }
    /* end test */

    /* test: CITIES
     * Planet 2 with a second cube map on unit 1, the lights of its cities,
     * added to the surface. On A neither unit has its own map: this is planet
     * 0 again, with planet 2's surface added where the lights should be. */
    panel(3, turn);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, surface[2]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, city);
    glEnable(GL_TEXTURE_CUBE_MAP);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
    sphere(0);
    glDisable(GL_TEXTURE_CUBE_MAP);
    glActiveTexture(GL_TEXTURE0);
    glDisable(GL_TEXTURE_CUBE_MAP);
    /* end test */
    int s0 = seen(0), s1 = seen(1), s2 = seen(2);

    glDisable(GL_CULL_FACE);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "PLANET 0");
    ab_label(PW + 8, PH + 8, "PLANET 1");
    ab_label(8, 8, "PLANET 2");
    ab_label(PW + 8, 8, "CITIES");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("surfaces on planets 0, 1, 2: %d %d %d (should be 0 1 2)", s0, s1, s2);
}
