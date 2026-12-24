/* 19-texture-units: cube maps and 2D textures on different texture units.
 *
 * Before a draw, gl4es binds each unit's 2D texture and gives its texture the
 * filter the program asked for. A decides whether a unit holds a cube map or
 * a 2D texture from what's enabled on the active unit, whichever unit it's
 * setting up, so with both kinds in use it misses one of them. Each panel is
 * plain OpenGL between a "test:" comment and "end test"; build.sh shows
 * those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 64   /* texture size */

/* Cube maps. The two skies are the same picture, one for each bauble. */
static GLuint moon, giant, earth, sky[2];
/* 2D textures, around a ball in s and down it in t. The stars, one picture
 * again, are behind the top panels. */
static GLuint clouds, green, red, gold, stars[2];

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

/* The cube maps' colors in direction (x, y, z). */
static void moon_color(float x, float y, float z, float c[3])
{
    float v = 0.62f + 0.13f * sinf(7 * x + 2 * y) * sinf(6 * y - z) + 0.12f * sinf(8 * z + 3 * x);
    c[0] = v, c[1] = v, c[2] = 0.95f * v;
}

static void giant_color(float x, float y, float z, float c[3])
{
    float band = 0.5f + 0.5f * sinf(10 * y + 0.4f * sinf(4 * x) + 0.4f * sinf(4 * z));
    c[0] = 0.75f + 0.20f * band, c[1] = 0.42f + 0.38f * band, c[2] = 0.22f + 0.38f * band;
}

static void earth_color(float x, float y, float z, float c[3])
{
    float land = ramp(-0.3f, 0.5f, sinf(4 * x + 2 * y) + sinf(5 * y - 3 * z + 1) + sinf(4.5f * z + 2 * x + 2));
    c[0] = 0.05f + 0.20f * land, c[1] = 0.25f + 0.33f * land, c[2] = 0.60f - 0.40f * land;
}

/* What the baubles reflect: a blue evening, with a window high in front. */
static void sky_color(float x, float y, float z, float c[3])
{
    float up = ramp(-0.6f, 0.9f, y), bar = fminf(fabsf(x + 0.35f), fabsf(y - 0.45f));
    float window = ramp(0.42f, 0.34f, fmaxf(fabsf(x + 0.35f), fabsf(y - 0.45f))) * ramp(0.02f, 0.08f, bar) * (z > 0);
    c[0] = 0.05f + 0.10f * up + 0.85f * window;
    c[1] = 0.10f + 0.18f * up + 0.75f * window;
    c[2] = 0.28f + 0.27f * up + 0.40f * window;
}

static GLuint cube_map(void (*color)(float, float, float, float[3]))
{
    GLubyte *img = malloc(4 * N * N);
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_CUBE_MAP, name);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    for (int face = 0; face < 6; face++) {
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                float s = (2 * i + 1.0f) / N - 1, t = (2 * j + 1.0f) / N - 1, c[3];
                float d[6][3] = {{1, -t, -s}, {-1, -t, s}, {s, 1, t}, {s, -1, -t}, {s, -t, 1}, {-s, -t, -1}};
                float *v = d[face], len = sqrtf(1 + s * s + t * t);
                color(v[0] / len, v[1] / len, v[2] / len, c);
                for (int k = 0; k < 3; k++)
                    img[4 * (j * N + i) + k] = byte(c[k]);
                img[4 * (j * N + i) + 3] = 255;
            }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
    }
    free(img);
    return name;
}

/* The 2D textures' colors, at u around the ball and v down it (0 to 1). */
static void stars_color(float u, float v, float c[4])
{
    int i = (int)(u * N), j = (int)(v * N), h = (i * 73 + j * 151 + i * j * 37) % 211;
    c[0] = c[1] = 0.05f + (h == 7 ? 0.6f : h == 90 ? 0.25f : 0);
    c[2] = c[0] + 0.03f, c[3] = 1;
}

static void clouds_color(float u, float v, float c[4])
{
    float a = 6.2831853f * u, b = 6.2831853f * v;
    c[0] = c[1] = c[2] = 1;
    c[3] = 0.9f * ramp(0.1f, 0.7f, sinf(2 * a + 2 * sinf(b)) * sinf(3 * b + sinf(a)));
}

static void green_color(float u, float v, float c[4])
{
    float snow = ramp(0.5f, 0.8f, sinf(6.2831853f * (6 * u + 2 * v)));
    c[0] = 0.02f + 0.68f * snow, c[1] = 0.40f + 0.35f * snow, c[2] = 0.08f + 0.62f * snow, c[3] = 1;
}

static void red_color(float u, float v, float c[4])
{
    c[0] = 0.62f + 0.06f * sinf(6.2831853f * 4 * u) * sinf(6.2831853f * 3 * v), c[1] = 0.03f, c[2] = 0.04f, c[3] = 1;
}

static void gold_color(float u, float v, float c[4])
{
    float zigzag = fabsf(v - 0.5f + 0.07f * sinf(6.2831853f * 8 * u));
    c[0] = 0.80f, c[1] = 0.55f, c[2] = 0.05f, c[3] = ramp(0.12f, 0.09f, zigzag);
}

static GLuint texture_2d(void (*color)(float, float, float[4]))
{
    GLubyte *img = malloc(4 * N * N);
    GLuint name;
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++) {
            float c[4];
            color((i + 0.5f) / N, (j + 0.5f) / N, c);
            for (int k = 0; k < 4; k++)
                img[4 * (j * N + i) + k] = byte(c[k]);
        }
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
    free(img);
    return name;
}

/* On both sides gl4es can bind a cube map to the wrong unit (PR18, demo 18),
 * but not right after it bound a 2D texture on the right one. So each unit
 * loads a 2D texture before its cube map, each bauble's sky stays bound to its
 * own unit, and in each frame the stars go before the cube maps on unit 0. */
void demo_init(void)
{
    glActiveTexture(GL_TEXTURE2);
    texture_2d(gold_color);
    sky[1] = cube_map(sky_color);
    glActiveTexture(GL_TEXTURE1);
    clouds = texture_2d(clouds_color);
    gold = texture_2d(gold_color);
    sky[0] = cube_map(sky_color);
    glActiveTexture(GL_TEXTURE0);
    stars[0] = texture_2d(stars_color);
    stars[1] = texture_2d(stars_color);
    green = texture_2d(green_color);
    red = texture_2d(red_color);
    moon = cube_map(moon_color);
    giant = cube_map(giant_color);
    earth = cube_map(earth_color);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its viewport,
 * and a view from 4.4 units away. */
static void panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.3f * PW / PH, 0.3f * PW / PH, -0.3f, 0.3f, 1, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, 0, -4.4f);
}

/* Reflected texture coordinates on the active unit, on or off. */
static void reflection(int on)
{
    static const GLenum coord[3] = {GL_S, GL_T, GL_R}, gen[3] = {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R};
    for (int i = 0; i < 3; i++) {
        glTexGeni(coord[i], GL_TEXTURE_GEN_MODE, GL_REFLECTION_MAP);
        on ? glEnable(gen[i]) : glDisable(gen[i]);
    }
}

/* A ball of radius r. cube says whether unit 0 has a cube map, looked up by
 * direction from the center, or a 2D texture; unit 1 has a 2D texture's. */
static void ball(float r, int cube)
{
    for (int j = 0; j < 20; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 40; i++)
            for (int k = 1; k >= 0; k--) {
                float a = 6.2831853f * i / 40, b = 3.1415927f * (j + k) / 20;
                float x = sinf(b) * sinf(a), y = cosf(b), z = sinf(b) * cosf(a);
                if (cube)
                    glMultiTexCoord3f(GL_TEXTURE0, x, y, z);
                else
                    glMultiTexCoord2f(GL_TEXTURE0, i / 40.0f, (j + k) / 20.0f);
                glMultiTexCoord2f(GL_TEXTURE1, i / 40.0f, (j + k) / 20.0f);
                glNormal3f(x, y, z);
                glVertex3f(r * x, r * y, r * z);
            }
        glEnd();
    }
}

/* A column of pixels down the middle of panel p. */
static void column(int p, GLubyte px[60][4])
{
    glReadPixels((p % 2) * PW + PW / 2, (p < 2) * PH + PH / 2 - 30, 1, 60, GL_RGBA, GL_UNSIGNED_BYTE, px);
}

void demo_draw(double t)
{
    float turn = (float)fmod(t * 18, 360), orbit = (float)t * 6.2831853f / 12;
    GLubyte px[60][4];
    int ok[4] = {0, 1, 0, 0};

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glColor3f(1, 1, 1);

    /* The stars, on unit 0. */
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);
    for (int p = 1; p >= 0; p--) {
        panel(p);
        glBindTexture(GL_TEXTURE_2D, stars[p]);
        glBegin(GL_QUADS);
        glTexCoord2f(0.4f * p, 1), glVertex3f(-2.4f, -1.8f, -1.6f);
        glTexCoord2f(0.4f * p + 1.333f, 1), glVertex3f(2.4f, -1.8f, -1.6f);
        glTexCoord2f(0.4f * p + 1.333f, 0), glVertex3f(2.4f, 1.8f, -1.6f);
        glTexCoord2f(0.4f * p, 0), glVertex3f(-2.4f, 1.8f, -1.6f);
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);

    /* test: CUBE MAPS ON 0
     * One unit: a moon, a planet and another moon, each with a cube map,
     * bound one after the other. On A only the first cube map after glEnable
     * gets its filter, the moon's. The planet's keeps the driver's default,
     * which needs mipmaps, so it's black. */
    glRotatef(15, 1, 0, 0);
    glEnable(GL_TEXTURE_CUBE_MAP);
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
        if (i != 1)
            glTranslatef((1 - i) * 1.45f * cosf(orbit), 0, (1 - i) * 1.45f * sinf(orbit));
        glRotatef(turn, 0, 1, 0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, i == 1 ? giant : moon);
        ball(i == 1 ? 0.85f : 0.22f, 1);
        glPopMatrix();
    }
    glDisable(GL_TEXTURE_CUBE_MAP);
    /* end test */
    column(0, px);
    ok[0] = px[30][0] > 60;

    /* test: CUBE MAP 0, 2D 1
     * The Earth: a cube map on unit 0, and clouds, a 2D texture, on unit 1.
     * Unit 0 is active when it's drawn. A doesn't bind the clouds, so the
     * Earth wears what unit 1 had before: the red bauble's gold zigzag. */
    panel(1);
    glRotatef(23, 1, 0, 0.4f);
    glRotatef(turn, 0, 1, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, clouds);
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, earth);
    glEnable(GL_TEXTURE_CUBE_MAP);
    ball(1, 1);
    glDisable(GL_TEXTURE_CUBE_MAP);
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    /* end test */
    column(1, px);
    for (int i = 0; i < 60; i++)
        if (px[i][0] > px[i][2] + 100)
            ok[1] = 0;

    /* test: 2D 0, CUBE MAP 1
     * A green bauble: its paint, a 2D texture, on unit 0, and the sky it
     * reflects, a cube map, added on unit 1. Unit 1 is active when it's
     * drawn. A doesn't bind the paint, so the bauble wears what unit 0 had
     * before: the stars. */
    panel(2);
    glRotatef(23, 1, 0, 0.4f);
    glRotatef(turn, 0, 1, 0);
    glBindTexture(GL_TEXTURE_2D, green);
    glEnable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_CUBE_MAP); /* sky[0] */
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
    reflection(1);
    ball(1, 0);
    reflection(0);
    glDisable(GL_TEXTURE_CUBE_MAP);
    glActiveTexture(GL_TEXTURE0);
    glDisable(GL_TEXTURE_2D);
    /* end test */
    column(2, px);
    for (int i = 0; i < 60; i++)
        if (px[i][1] > px[i][0] + 20 && px[i][1] > px[i][2] + 10)
            ok[2] = 1;

    /* test: 2D 0, 2D 1, CUBE 2
     * A red bauble with a gold zigzag, 2D textures on units 0 and 1, and the
     * sky on unit 2. Unit 0 is active when it's drawn. A binds both 2D
     * textures but doesn't give the cube map its filter, so there's nothing
     * to reflect: the bauble is dull. */
    panel(3);
    glRotatef(23, 1, 0, 0.4f);
    glRotatef(turn, 0, 1, 0);
    glActiveTexture(GL_TEXTURE2);
    glEnable(GL_TEXTURE_CUBE_MAP); /* sky[1] */
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
    reflection(1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gold);
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, red);
    glEnable(GL_TEXTURE_2D);
    ball(1, 0);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE2);
    reflection(0);
    glDisable(GL_TEXTURE_CUBE_MAP);
    glActiveTexture(GL_TEXTURE0);
    /* end test */
    column(3, px);
    ok[3] = px[30][2] > 50;

    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "CUBE MAPS ON 0");
    ab_label(PW + 8, PH + 8, "CUBE MAP 0, 2D 1");
    ab_label(8, 8, "2D 0, CUBE MAP 1");
    ab_label(PW + 8, 8, "2D 0, 2D 1, CUBE 2");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("textures right in each panel: planet %d, clouds %d, paint %d, reflection %d (should be 1 1 1 1)",
              ok[0], ok[1], ok[2], ok[3]);
}
