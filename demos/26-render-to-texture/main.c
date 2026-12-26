/* 26-render-to-texture: framebuffer objects without the hardware test.
 *
 * gl4es can ask the driver at the start what it's able to do. Where it
 * doesn't, as on this page, A assumed 0 color attachments and refused to
 * attach a texture to a framebuffer object. So nothing could be drawn into a
 * texture, nor read back from one. Each panel is plain OpenGL between a "test:"
 * comment and "end test"; build.sh shows those blocks on the page. */
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <math.h>
#include <stdlib.h>

#include "ab.h"
#ifndef __APPLE__
#include <GL/glext.h>
#endif

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define TAU 6.2831853f
#define N 128    /* the pictures' size */
#define SMALL 64 /* the glow's */
#define DOTS 32  /* the halftone's: one dot per texel */

/* A texture, and the framebuffer object that draws into it. */
typedef struct {
    GLuint texture, fbo;
    int size;
} Canvas;

static Canvas picture, mirror, sign, glow, tiny;
static GLint window_fbo; /* what the harness draws into: 0 on the page */

static Canvas canvas(int size)
{
    Canvas c = {0, 0, size};
    GLuint depth;
    glGenTextures(1, &c.texture);
    glBindTexture(GL_TEXTURE_2D, c.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER_EXT, depth);
    glRenderbufferStorage(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT16, size, size);
    glGenFramebuffers(1, &c.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER_EXT, c.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, c.texture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, depth);
    glBindFramebuffer(GL_FRAMEBUFFER_EXT, (GLuint)window_fbo);
    return c;
}

void demo_init(void)
{
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &window_fbo);
    picture = canvas(N);
    mirror = canvas(N);
    sign = canvas(N);
    glow = canvas(SMALL);
    tiny = canvas(DOTS);
}

/* Look into a w x h rectangle, or straight at it if there's no `zoom`. */
static void view(int x, int y, int w, int h, float zoom)
{
    glViewport(x, y, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (zoom > 0)
        glFrustum(-zoom * w / h, zoom * w / h, -zoom, zoom, 1, 40);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* From here on, everything is drawn into the canvas. */
static void draw_into(const Canvas *c, float r, float g, float b)
{
    glBindFramebuffer(GL_FRAMEBUFFER_EXT, c->fbo);
    glViewport(0, 0, c->size, c->size);
    glClearColor(r, g, b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

/* And from here on into the window again. */
static void draw_into_window(void)
{
    glBindFramebuffer(GL_FRAMEBUFFER_EXT, (GLuint)window_fbo);
}

/* A rectangle from -1 to 1 (times w and h), with a texture's whole picture. */
static void quad(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0), glVertex2f(x - w, y - h);
    glTexCoord2f(1, 0), glVertex2f(x + w, y - h);
    glTexCoord2f(1, 1), glVertex2f(x + w, y + h);
    glTexCoord2f(0, 1), glVertex2f(x - w, y + h);
    glEnd();
}

/* A vertical gradient behind everything. */
static void sky(float r0, float g0, float b0, float r1, float g1, float b1)
{
    glBegin(GL_QUADS);
    glColor3f(r0, g0, b0), glVertex2f(-1, -1), glVertex2f(1, -1);
    glColor3f(r1, g1, b1), glVertex2f(1, 1), glVertex2f(-1, 1);
    glEnd();
}

static void cube(int textured)
{
    static const signed char face[6][4][3] = {
        {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},     {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
        {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},     {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
        {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},     {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}};
    static const float shade[6] = {1.0f, 1.0f, 0.8f, 0.8f, 0.9f, 0.6f};
    static const float color[6][3] = {{0.95f, 0.35f, 0.25f}, {0.20f, 0.65f, 0.75f}, {0.98f, 0.78f, 0.20f},
                                      {0.45f, 0.30f, 0.80f}, {0.95f, 0.95f, 0.90f}, {0.25f, 0.60f, 0.30f}};
    glBegin(GL_QUADS);
    for (int f = 0; f < 6; f++) {
        textured ? glColor3f(shade[f], shade[f], shade[f]) : glColor3fv(color[f]);
        for (int c = 0; c < 4; c++) {
            glTexCoord2f(c == 1 || c == 2, c > 1);
            glVertex3f(face[f][c][0], face[f][c][1], face[f][c][2]);
        }
    }
    glEnd();
}

/* A sailing boat on the horizon at y = 0, with the sun behind it. */
static void harbor(float t)
{
    float x = 0.45f * sinf(t * TAU / 20), roll = 4 * sinf(t * TAU / 5);
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0f, 0.93f, 0.65f), glVertex2f(-0.4f, 0.42f);
    for (int i = 0; i <= 32; i++)
        glVertex2f(-0.4f + 0.18f * cosf(i * TAU / 32), 0.42f + 0.24f * sinf(i * TAU / 32));
    glEnd();
    glPushMatrix();
    glTranslatef(x, 0, 0);
    glRotatef(roll, 0, 0, 1);
    glBegin(GL_TRIANGLES);
    glColor3f(0.97f, 0.95f, 0.90f), glVertex2f(0.02f, 0.16f), glVertex2f(0.24f, 0.16f), glVertex2f(0.02f, 0.86f);
    glColor3f(0.85f, 0.25f, 0.20f), glVertex2f(-0.02f, 0.16f), glVertex2f(-0.02f, 0.72f), glVertex2f(-0.18f, 0.16f);
    glEnd();
    glBegin(GL_QUADS);
    glColor3f(0.35f, 0.18f, 0.10f), glVertex2f(-0.17f, -0.02f), glVertex2f(0.17f, -0.02f), glVertex2f(0.27f, 0.12f), glVertex2f(-0.25f, 0.12f);
    glEnd();
    glPopMatrix();
}

/* A neon star in a ring, as lines `width` wide. */
static void neon(float t, float width)
{
    float turn = t * TAU / 30;
    glBegin(GL_TRIANGLE_STRIP);
    glColor3f(0.20f, 0.75f, 1.0f);
    for (int i = 0; i <= 64; i++)
        for (int k = 0; k < 2; k++)
            glVertex2f((0.78f + (k ? width : -width)) * cosf(i * TAU / 64), (0.78f + (k ? width : -width)) * sinf(i * TAU / 64));
    glEnd();
    glBegin(GL_TRIANGLE_STRIP);
    glColor3f(1.0f, 0.25f, 0.55f);
    for (int i = 0; i <= 10; i++)
        for (int k = 0; k < 2; k++) {
            float r = (i & 1 ? 0.24f : 0.56f) + (k ? width : -width) * 1.5f, a = turn + i * TAU / 10;
            glVertex2f(r * sinf(a), r * cosf(a));
        }
    glEnd();
}

/* The brightest channel of a pixel in the window: black on A. */
static int light(int x, int y)
{
    GLubyte px[4];
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    return px[0] > px[1] ? (px[0] > px[2] ? px[0] : px[2]) : (px[1] > px[2] ? px[1] : px[2]);
}

void demo_draw(double t)
{
    float s = (float)t;
    int box, water, halo, dots = 0;

    draw_into_window();
    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* test: PICTURE
     * A turning cube drawn into a texture, with a depth buffer of its own. The
     * box wears that picture on every side. On A it's black. */
    draw_into(&picture, 0.80f, 0.86f, 0.90f);
    view(0, 0, N, N, 0.35f);
    glTranslatef(0, 0, -6);
    glRotatef(30, 1, 0, 0);
    glRotatef(s * 36, 0, 1, 0);
    glEnable(GL_DEPTH_TEST);
    cube(0);
    draw_into_window();
    view(0, PH, PW, PH, 0.35f);
    glTranslatef(0, 0.25f, -5);
    glRotatef(20, 1, 0, 0);
    glRotatef(-s * 24, 0, 1, 0);
    glScalef(0.85f, 0.85f, 0.85f);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, picture.texture);
    cube(1);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    /* end test */
    box = light(PW / 2, PH + PH / 2 + 10) > 60;

    /* test: WATER
     * A boat, drawn into the panel and into a texture. The water is that
     * texture upside down, with waves in its coordinates. On A it's black. */
    draw_into(&mirror, 0, 0, 0);
    view(0, 0, N, N, 0);
    glTranslatef(0, -1, 0); /* only what's above the horizon */
    glScalef(1, 2, 1);
    sky(1.0f, 0.70f, 0.45f, 0.35f, 0.45f, 0.75f);
    harbor(s);
    draw_into_window();
    view(PW, PH, PW, PH, 0);
    glTranslatef(0, -0.1f, 0);
    glPushMatrix();
    glScalef(1, 1.1f, 1);
    sky(1.0f, 0.70f, 0.45f, 0.35f, 0.45f, 0.75f);
    harbor(s);
    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, mirror.texture);
    for (int j = 0; j < 24; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        glColor3f(0.62f, 0.72f, 0.80f);
        for (int i = 0; i <= 1; i++)
            for (int k = 0; k < 2; k++) {
                float down = (j + k) / 24.0f, wave = 0.05f * down * sinf(26 * sqrtf(down) - s * TAU / 2);
                glTexCoord2f(i + wave, down * 0.9f);
                glVertex2f(2.0f * i - 1, -0.9f * down);
            }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
    /* end test */
    water = light(PW + 30, PH + 40) > 40;

    /* test: GLOW
     * A neon sign and its glow: the sign drawn into a texture, that one blurred
     * into a smaller one, and the result added. On A it doesn't glow. */
    draw_into(&sign, 0, 0, 0);
    view(0, 0, N, N, 0);
    neon(s, 0.07f);
    draw_into(&glow, 0, 0, 0);
    view(0, 0, SMALL, SMALL, 0);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBindTexture(GL_TEXTURE_2D, sign.texture);
    for (int i = 0; i < 49; i++) {
        float x = (i % 7 - 3) / 3.0f, y = (i / 7 - 3) / 3.0f, weight = 0.09f * expf(-1.5f * (x * x + y * y));
        glColor3f(weight, weight, weight);
        quad(0.16f * x, 0.16f * y, 1, 1);
    }
    draw_into_window();
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    view(PW / 2 - 85, 16, 160, 160, 0);
    neon(s, 0.025f);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, glow.texture);
    glColor3f(1, 1, 1);
    quad(0, 0, 1, 1);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    /* end test */
    halo = light(PW / 2 - 5 + 53, 96) > 60; /* between the star and the ring */

    /* test: READ BACK
     * The boat again, 32 x 32, read with glGetTexImage and drawn as one dot per
     * texel. gl4es attaches the texture to a framebuffer object for that too,
     * so A reads nothing. */
    static GLubyte texel[DOTS][DOTS][4];
    draw_into(&tiny, 0.35f, 0.45f, 0.75f);
    view(0, 0, DOTS, DOTS, 0);
    glTranslatef(0, -0.5f, 0);
    glScalef(1, 1.35f, 1);
    sky(1.0f, 0.70f, 0.45f, 0.35f, 0.45f, 0.75f);
    harbor(s);
    draw_into_window();
    glBindTexture(GL_TEXTURE_2D, tiny.texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, texel);
    view(PW, 0, PW, PH, 0);
    glScalef(2.0f / PW, 2.0f / PH, 1); /* pixels from the middle */
    glBegin(GL_QUADS);
    for (int j = 0; j < DOTS; j++)
        for (int i = 0; i < DOTS; i++) {
            const GLubyte *p = texel[j][i];
            float x = 6.0f * (i - DOTS / 2) + 3, y = 4.5f * (j - DOTS / 2) - 11, size = 0.6f + 2.2f * (p[0] + p[1] + p[2]) / 765;
            glColor3ubv(p);
            glVertex2f(x - size, y), glVertex2f(x, y - size), glVertex2f(x + size, y), glVertex2f(x, y + size);
        }
    glEnd();
    /* end test */
    for (int j = 0; j < DOTS; j++)
        for (int i = 0; i < DOTS; i++)
            dots += texel[j][i][0] > 0;

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.85f, 0.85f, 0.90f);
    ab_label(8, PH + 9, "PICTURE");
    ab_label(PW + 8, PH + 9, "WATER");
    ab_label(8, 9, "GLOW");
    ab_label(PW + 8, PH - 22, "READ BACK");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("picture %d, water %d, glow %d, texels read back %d (should be 1, 1, 1, 1024)", box, water, halo, dots);
}
