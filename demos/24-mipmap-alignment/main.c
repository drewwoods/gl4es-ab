/* 24-mipmap-alignment: small mipmap levels read with padding they lack.
 *
 * With GL_GENERATE_MIPMAP gl4es makes the levels itself, without padding
 * between rows, but A uploads them with the program's GL_UNPACK_ALIGNMENT, 4
 * unless it's set. Levels whose rows aren't a multiple of 4 bytes then have
 * their rows read from the wrong place, the last ones from behind the buffer.
 * Each panel is plain OpenGL between a "test:" comment and "end test"; build.sh
 * shows those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180

static GLuint meadow, mosaic, pole, fence;

static float noise(int i, int j)
{
    unsigned h = (unsigned)i * 374761393u + (unsigned)j * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535;
}

/* GL_UNPACK_ALIGNMENT stays 4, the default. That's right for the images below:
 * their rows are a multiple of 4 bytes. */
static GLuint mipmapped(int w, int h, GLenum format, const void *img)
{
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, img);
    return name;
}

void demo_init(void)
{
    GLubyte grass[16][16], tile[16][16][3], stripe[256][4][3], wire[32][32];
    for (int j = 0; j < 16; j++)
        for (int i = 0; i < 16; i++) {
            static const GLubyte color[4][3] = {{40, 110, 170}, {235, 225, 200}, {200, 90, 50}, {235, 225, 200}};
            grass[j][i] = (GLubyte)(110 + 90 * noise(i, j));
            for (int k = 0; k < 3; k++)
                tile[j][i][k] = (i % 8 == 0 || j % 8 == 0) ? 90 : color[(i / 8) + 2 * (j / 8)][k];
        }
    /* 4 texels around the pole, 256 up: a red stripe that winds once per 64. */
    for (int j = 0; j < 256; j++)
        for (int i = 0; i < 4; i++) {
            float edge = fabsf(fmodf(j + 16.0f * i, 64) - 32) - 16, red = edge < -1 ? 0 : edge > 1 ? 1 : (edge + 1) / 2;
            stripe[j][i][0] = (GLubyte)(245 - 40 * red);
            stripe[j][i][1] = stripe[j][i][2] = (GLubyte)(245 - 215 * red);
        }
    for (int j = 0; j < 32; j++)
        for (int i = 0; i < 32; i++)
            wire[j][i] = (i + j) % 16 < 4 || (i - j + 32) % 16 < 4 ? 255 : 0;
    meadow = mipmapped(16, 16, GL_LUMINANCE, grass);
    mosaic = mipmapped(16, 16, GL_RGB, tile);
    pole = mipmapped(4, 256, GL_RGB, stripe);
    fence = mipmapped(32, 32, GL_ALPHA, wire);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its viewport,
 * and a view into it over an even sky. */
static void panel(int p, float r, float g, float b)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glColor3f(r, g, b);
    glRectf(-1, -1, 1, 1);
    glColor3f(1, 1, 1);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glFrustum(-0.5f * PW / PH, 0.5f * PW / PH, -0.5f, 0.5f, 1, 300);
    glMatrixMode(GL_MODELVIEW);
}

/* Flat land up to a distance of 10, then a slope up to a crest at 40, with a
 * copy of the texture per `repeat` units. The slope shows the small levels. */
static void ground(float repeat, float moved)
{
    static const float profile[3][3] = {{-1.6f, -1, 1}, {-1.6f, -10, 10}, {5, -40, 41}}; /* y, z, way */
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i < 3; i++)
        for (int side = -40; side <= 40; side += 80) {
            glTexCoord2f(side / repeat, (moved + profile[i][2]) / repeat);
            glVertex3f((float)side, profile[i][0], profile[i][1]);
        }
    glEnd();
}

/* A round pole at (x, z), as high as the texture. */
static void column(float x, float z, float turn)
{
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 16; i++) {
        float a = i * 6.2831853f / 16, u = i / 16.0f + turn;
        glTexCoord2f(u, 0), glVertex3f(x + 0.25f * sinf(a), -1.5f, z + 0.25f * cosf(a));
        glTexCoord2f(u, 1), glVertex3f(x + 0.25f * sinf(a), 2.3f, z + 0.25f * cosf(a));
    }
    glEnd();
}

/* The spread of a channel's row means between `low` and `high` pixels above
 * the lower edge of panel p: small for an even floor, large for stripes. */
static float spread(int p, int low, int high)
{
    static GLubyte px[PH][PW][4];
    float least = 255, most = 0;
    glReadPixels((p % 2) * PW, (p < 2) * PH + low, PW, high - low, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int j = 0; j < high - low; j++) {
        float mean = 0;
        for (int i = 0; i < PW; i++)
            mean += px[j][i][1] / (float)PW;
        least = mean < least ? mean : least;
        most = mean > most ? mean : most;
    }
    return most - least;
}

void demo_draw(double t)
{
    float uneven[3], red;

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* test: LUMINANCE
     * A meadow: a 16 x 16 texture with one byte per texel. Its 2 x 2 level has
     * rows of 2 bytes. On A the second row comes from behind the buffer, and
     * where that level is drawn the meadow has stripes. */
    panel(0, 0.62f, 0.76f, 0.90f);
    glBindTexture(GL_TEXTURE_2D, meadow);
    glColor3f(0.55f, 0.85f, 0.35f);
    ground(1.5f, (float)fmod(t, 1.5));
    /* end test */
    uneven[0] = spread(0, 72, 108);

    /* test: RGB
     * A mosaic, with 3 bytes per texel. The 2 x 2 level has rows of 6 bytes, and
     * A takes the second from 8 on: other colors, and two bytes too far. */
    panel(1, 0.20f, 0.18f, 0.24f);
    glBindTexture(GL_TEXTURE_2D, mosaic);
    glColor3f(1, 1, 1);
    ground(1.5f, (float)fmod(t, 1.5));
    /* end test */
    uneven[1] = spread(1, 90, 108);

    /* test: NARROW
     * Barber's poles: 4 x 256 texels of RGB. From the second level on, no row
     * is a multiple of 4 bytes and there are many of them. On A only the
     * nearest poles, which use the first level, have a proper stripe. */
    panel(2, 0.16f, 0.20f, 0.30f);
    glBindTexture(GL_TEXTURE_2D, pole);
    glColor3f(1, 1, 1);
    for (int i = 0; i < 6; i++) {
        column(-1.3f, -2.7f - 2.4f * i, (float)t / 4);
        column(1.3f, -2.7f - 2.4f * i, -(float)t / 4);
    }
    /* end test */
    {
        /* A pole in the middle distance: red or white, so red is never low. */
        GLubyte px[24][4];
        glReadPixels(PW / 2 - 56, 100, 24, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
        red = 255;
        for (int i = 0; i < 24; i++)
            if (px[i][0] > 60 && px[i][0] < red) /* not the sky */
                red = px[i][0];
    }

    /* test: ALPHA
     * A net over land, a 32 x 32 texture with only alpha. Far away it should
     * turn into an even veil. On A it has stripes there. */
    panel(3, 0.10f, 0.32f, 0.40f);
    glBindTexture(GL_TEXTURE_2D, fence);
    glColor3f(0.95f, 0.90f, 0.75f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ground(1.5f, (float)fmod(t, 1.5));
    glDisable(GL_BLEND);
    /* end test */
    uneven[2] = spread(3, 72, 108);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.10f, 0.12f, 0.18f);
    ab_label(8, AB_H - 22, "LUMINANCE");
    glColor3f(0.85f, 0.85f, 0.90f);
    ab_label(PW + 8, AB_H - 22, "RGB");
    ab_label(84, 9, "NARROW");
    ab_label(PW + 8, PH - 22, "ALPHA");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("stripes far away: luminance %.0f, rgb %.0f, alpha %.0f (should be below 10); least red on a pole %.0f (should be over 150)",
              uneven[0], uneven[1], uneven[2], red);
}
