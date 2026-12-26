/* 21-copy-tex-image: textures made from the framebuffer.
 *
 * glCopyTexImage2D on a new texture went straight to the driver on A, so
 * gl4es itself thinks the texture is still empty and draws without it. And
 * glCopyTexSubImage2D into an RGB texture took a detour over the CPU. Each
 * panel first draws a small scene, copies it into a texture, and then draws
 * something with that. Each panel is plain OpenGL between a "test:" comment
 * and "end test"; build.sh shows those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 128  /* texture size */
#define CHECK_EVERY 240 /* frames between checks: reading pixels takes time */

static GLuint tv, old_tv, floor_tex, box;

static GLuint new_texture(GLenum min_filter)
{
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return name;
}

void demo_init(void)
{
    /* These three stay without an image: glCopyTexImage2D brings the first. */
    tv = new_texture(GL_LINEAR);
    old_tv = new_texture(GL_LINEAR);
    floor_tex = new_texture(GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    /* This one gets an empty image, and glCopyTexSubImage2D fills it. */
    box = new_texture(GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, N, N, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
}

static void view(int x, int y, int w, int h, float zoom)
{
    glViewport(x, y, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-zoom * w / h, zoom * w / h, -zoom, zoom, 1, 40);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* Fill a rectangle of the window with a vertical gradient. */
static void backdrop(int x, int y, int w, int h, const float low[3], const float high[3])
{
    glScissor(x, y, w, h);
    glEnable(GL_SCISSOR_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glViewport(x, y, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBegin(GL_QUADS);
    glColor3fv(low), glVertex2f(-1, -1), glVertex2f(1, -1);
    glColor3fv(high), glVertex2f(1, 1), glVertex2f(-1, 1);
    glEnd();
    glEnable(GL_DEPTH_TEST);
}

/* Every corner of the unit cube, face by face, with texture coordinates. */
static void cube(const float color[6][3])
{
    static const signed char face[6][4][3] = {
        {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},     {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
        {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},     {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
        {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},     {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}};
    glBegin(GL_QUADS);
    for (int f = 0; f < 6; f++) {
        glColor3fv(color[f]);
        for (int c = 0; c < 4; c++) {
            glTexCoord2f(c == 1 || c == 2, c > 1);
            glVertex3f(face[f][c][0], face[f][c][1], face[f][c][2]);
        }
    }
    glEnd();
}

/* What gets copied: a cube of six colors turning before an evening sky, in the
 * lower left N x N pixels of panel p. */
static void scene(int p, float turn)
{
    static const float low[3] = {0.95f, 0.55f, 0.25f}, high[3] = {0.15f, 0.20f, 0.50f};
    static const float color[6][3] = {{0.90f, 0.15f, 0.15f}, {0.10f, 0.65f, 0.75f}, {0.95f, 0.80f, 0.15f},
                                      {0.35f, 0.25f, 0.80f}, {0.95f, 0.95f, 0.95f}, {0.15f, 0.60f, 0.25f}};
    int x = (p % 2) * PW, y = (p < 2) * PH;
    backdrop(x, y, N, N, low, high);
    view(x, y, N, N, 0.35f);
    glTranslatef(0, 0, -6);
    glRotatef(30, 1, 0, 0);
    glRotatef(turn, 0, 1, 0);
    cube(color);
}

/* Paint over the scene, and look into the panel. */
static void room(int p)
{
    static const float low[3] = {0.16f, 0.15f, 0.20f}, high[3] = {0.05f, 0.05f, 0.08f};
    backdrop((p % 2) * PW, (p < 2) * PH, PW, PH, low, high);
    view((p % 2) * PW, (p < 2) * PH, PW, PH, 0.35f);
    glTranslatef(0, 0.22f, -5);
}

/* A television with a bulging screen, which shows the bound texture. */
static void television(float r, float g, float b)
{
    const float side[3] = {0.45f * r, 0.45f * g, 0.45f * b}, front[3] = {r, g, b};
    float color[6][3];
    for (int f = 0; f < 6; f++)
        for (int k = 0; k < 3; k++)
            color[f][k] = f ? side[k] : front[k];
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glScalef(1.22f, 1, 0.45f);
    cube(color);
    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    for (int j = 0; j < 8; j++) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 8; i++)
            for (int k = 1; k >= 0; k--) {
                float s = i / 8.0f, t = (j + k) / 8.0f, x = 2 * s - 1, y = 2 * t - 1;
                glTexCoord2f(s, t);
                glVertex3f(1.06f * x, 0.84f * y, 0.47f + 0.12f * (1 - x * x) * (1 - y * y));
            }
        glEnd();
    }
}

void demo_draw(double t)
{
    static const float white[6][3] = {{1, 1, 1}, {1, 1, 1}, {0.8f, 0.8f, 0.8f}, {0.8f, 0.8f, 0.8f}, {0.9f, 0.9f, 0.9f}, {0.6f, 0.6f, 0.6f}};
    static int frame, ok[4];
    float turn = (float)fmod(t * 36, 360), sway = 22 * sinf((float)t * 6.2831853f / 10);
    GLubyte px[4];

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* test: NEW TEXTURE, RGB
     * The television shows the scene, copied with glCopyTexImage2D, which
     * also creates the texture. On A the screen stays white. */
    scene(0, turn);
    glBindTexture(GL_TEXTURE_2D, tv);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, PH, N, N, 0);
    room(0);
    glRotatef(sway, 0, 1, 0);
    television(0.55f, 0.30f, 0.16f);
    glDisable(GL_TEXTURE_2D);
    /* end test */

    /* test: LUMINANCE
     * An old television: the same with one gray channel, which GL takes from
     * red. White on A as well. */
    scene(1, turn);
    glBindTexture(GL_TEXTURE_2D, old_tv);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, PW, PH, N, N, 0);
    room(1);
    glRotatef(-sway, 0, 1, 0);
    television(0.34f, 0.36f, 0.40f);
    glDisable(GL_TEXTURE_2D);
    /* end test */

    /* test: WITH MIPMAPS
     * A floor of moving pictures. GL_GENERATE_MIPMAP is on, so each copy has
     * to renew the smaller levels too, or the far tiles would stand still.
     * White on A. */
    scene(2, turn);
    glBindTexture(GL_TEXTURE_2D, floor_tex); /* GL_LINEAR_MIPMAP_LINEAR */
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, N, N, 0);
    room(2);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0), glVertex3f(-12, -1.2f, 3.2f);
    glTexCoord2f(16, 0), glVertex3f(12, -1.2f, 3.2f);
    glTexCoord2f(16, 24), glVertex3f(12, -1.2f, -32.8f);
    glTexCoord2f(0, 24), glVertex3f(-12, -1.2f, -32.8f);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    /* end test */

    /* test: SUB IMAGE, RGB
     * A box with the scene on its sides. The texture had an (empty) image
     * already, so this one is right on both. But A reads the pixels back and
     * uploads them again; B copies them on the GPU. */
    scene(3, turn);
    glBindTexture(GL_TEXTURE_2D, box);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, PW, 0, N, N);
    room(3);
    glEnable(GL_TEXTURE_2D);
    glRotatef(20, 1, 0, 0);
    glRotatef(-turn, 0, 1, 0);
    glScalef(0.8f, 0.8f, 0.8f);
    cube(white);
    glDisable(GL_TEXTURE_2D);
    /* end test */

    /* The middle of each picture is the cube or the sky, never white. */
    if (frame++ % CHECK_EVERY == 0) {
        static const short spot[4][2] = {{PW / 2, PH + 100}, {PW + PW / 2, PH + 100}, {PW / 2, 40}, {PW + PW / 2, PH / 2}};
        for (int p = 0; p < 4; p++) {
            glReadPixels(spot[p][0], spot[p][1], 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
            ok[p] = px[0] < 250 || px[1] < 250 || px[2] < 250;
        }
    }

    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "NEW TEXTURE, RGB");
    ab_label(PW + 8, PH + 8, "LUMINANCE");
    ab_label(8, PH - 22, "WITH MIPMAPS");
    ab_label(PW + 8, 8, "SUB IMAGE, RGB");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("picture in each panel: rgb %d, luminance %d, mipmaps %d, sub image %d (should be 1 1 1 1)",
              ok[0], ok[1], ok[2], ok[3]);
}
