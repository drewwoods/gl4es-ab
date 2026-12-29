/* 29-single-quad-strip: quad strips with a single quad.
 *
 * gl4es cuts off the vertices at the end of a glBegin or glDrawArrays that
 * don't complete a primitive. For GL_QUAD_STRIP A wanted more than 4, though
 * one quad takes exactly 4, so such strips weren't drawn at all. Each panel
 * is plain OpenGL between a "test:" comment and "end test"; build.sh shows
 * those blocks on the page. */
#include <math.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define TAU 6.2831853f
#define SLATS 9
#define CHECK_EVERY 240 /* frames between checks: reading pixels takes time */

static GLuint card;

static void diamond(float x, float y, float s)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x, y - s, 0.004f);
    glVertex3f(x + 0.7f * s, y, 0.004f);
    glVertex3f(x, y + s, 0.004f);
    glVertex3f(x - 0.7f * s, y, 0.004f);
    glEnd();
}

void demo_init(void)
{
    card = glGenLists(1);
    /* test: CARDS
     * A playing card in a display list: a strip of one quad, and seven
     * diamonds on it. On A the diamonds float in the air. */
    glNewList(card, GL_COMPILE);
    glBegin(GL_QUAD_STRIP);
    glVertex2f(-0.7f, 0);
    glVertex2f(0.7f, 0);
    glVertex2f(-0.7f, 2);
    glVertex2f(0.7f, 2);
    glEnd();
    glColor3f(0.85f, 0.15f, 0.12f);
    for (int i = 0; i < 6; i++)
        diamond(i % 2 ? 0.35f : -0.35f, 0.4f + 0.6f * (i / 2), 0.17f); /* a GL_TRIANGLE_FAN each */
    diamond(0, 1.3f, 0.17f);
    glEndList();
    /* end test */
}

/* Fill panel p with a vertical gradient, and look into it. */
static void view(int p, float zoom, const float low[3], const float high[3])
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);
    glColor3fv(low), glVertex2f(-1, -1), glVertex2f(1, -1);
    glColor3fv(high), glVertex2f(1, 1), glVertex2f(-1, 1);
    glEnd();
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glFrustum(-zoom * PW / PH, zoom * PW / PH, -zoom, zoom, 1, 60);
    glMatrixMode(GL_MODELVIEW);
}

/* Is the pixel where the current matrices put x, y, z more red than blue?
 * The single quads are, what's behind them isn't. */
static int warm(float x, float y, float z)
{
    GLfloat m[16], p[16], e[4], c[4];
    GLint v[4];
    GLubyte px[4];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    glGetFloatv(GL_PROJECTION_MATRIX, p);
    glGetIntegerv(GL_VIEWPORT, v);
    for (int i = 0; i < 4; i++)
        e[i] = m[i] * x + m[4 + i] * y + m[8 + i] * z + m[12 + i];
    for (int i = 0; i < 4; i++)
        c[i] = p[i] * e[0] + p[4 + i] * e[1] + p[8 + i] * e[2] + p[12 + i] * e[3];
    glReadPixels(v[0] + (int)((c[0] / c[3] + 1) * v[2] / 2), v[1] + (int)((c[1] / c[3] + 1) * v[3] / 2),
                 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    return px[0] > px[2] + 10;
}

/* The mill without its sails: ground, an eight-sided tower and its cap. */
static void mill(void)
{
    glColor3f(0.25f, 0.42f, 0.24f);
    glBegin(GL_QUADS);
    glVertex3f(-9, 0, 5), glVertex3f(9, 0, 5), glVertex3f(9, 0, -9), glVertex3f(-9, 0, -9);
    glEnd();
    for (int i = 0; i < 8; i++) { /* two quads high, so these strips are drawn on A too */
        float a = TAU * i / 8, b = TAU * (i + 1) / 8, light = 0.62f + 0.25f * cosf(a - 0.4f);
        glColor3f(light * 0.85f, light * 0.90f, light);
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k < 3; k++) {
            float r = 1 - 0.2f * k;
            glVertex3f(r * sinf(a), 1.2f * k, r * cosf(a));
            glVertex3f(r * sinf(b), 1.2f * k, r * cosf(b));
        }
        glEnd();
        glColor3f(light * 0.45f, light * 0.50f, light * 0.65f);
        glBegin(GL_TRIANGLES);
        glVertex3f(0.75f * sinf(a), 2.35f, 0.75f * cosf(a));
        glVertex3f(0.75f * sinf(b), 2.35f, 0.75f * cosf(b));
        glVertex3f(0, 3.1f, 0);
        glEnd();
    }
}

/* What the window looks out on: sky, a sun, hills, and the frame around it. */
static void window(void)
{
    glPushMatrix();
    glTranslatef(0, 0, -1.1f);
    glColor3f(0.42f, 0.64f, 0.92f);
    glRectf(-2.4f, -1.75f, 2.4f, 1.75f);
    glPopMatrix();
    glColor3f(0.80f, 0.88f, 1);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 32; i++)
        glVertex3f(0.8f + 0.3f * cosf(TAU * i / 32), 0.6f + 0.3f * sinf(TAU * i / 32), -1);
    glEnd();
    glColor3f(0.20f, 0.45f, 0.42f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-2.4f, -1.7f, -0.9f), glVertex3f(0.4f, -1.7f, -0.9f), glVertex3f(-1.2f, 0.2f, -0.9f);
    glColor3f(0.16f, 0.36f, 0.38f);
    glVertex3f(-0.9f, -1.7f, -0.8f), glVertex3f(2.4f, -1.7f, -0.8f), glVertex3f(0.9f, -0.3f, -0.8f);
    glEnd();
    glColor3f(0.42f, 0.45f, 0.52f);
    glRectf(-2.2f, 1.35f, 2.2f, 1.6f);
    glRectf(-2.2f, -1.6f, 2.2f, -1.35f);
    glRectf(-2.2f, -1.35f, -1.75f, 1.35f);
    glRectf(1.75f, -1.35f, 2.2f, 1.35f);
}

void demo_draw(double t)
{
    static const float felt[2][3] = {{0.05f, 0.20f, 0.17f}, {0.03f, 0.11f, 0.12f}}, sky[2][3] = {{0.62f, 0.78f, 0.95f}, {0.20f, 0.42f, 0.75f}},
                       wall[2][3] = {{0.17f, 0.16f, 0.24f}, {0.11f, 0.10f, 0.16f}}, dusk[2][3] = {{0.10f, 0.12f, 0.20f}, {0.04f, 0.05f, 0.10f}};
    static int frame, ok[4];
    int check = frame++ % CHECK_EVERY == 0;
    float wave = sinf((float)t * TAU / 6);

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    view(0, 0.30f, felt[0], felt[1]);
    glTranslatef(0, -1.1f, -6);
    for (int i = 0; i < 5; i++) {
        glPushMatrix();
        glRotatef((2 - i) * (17 + 5 * wave), 0, 0, 1);
        glTranslatef(0, 0.35f, 0.02f * i);
        glColor3f(0.96f - 0.14f * (i % 2), 0.92f - 0.16f * (i % 2), 0.80f - 0.18f * (i % 2));
        glCallList(card);
        if (check && i == 4)
            ok[0] = warm(0.55f, 1.85f, 0);
        glPopMatrix();
    }

    view(1, 0.30f, sky[0], sky[1]);
    glTranslatef(0, -1.6f, -8.5f);
    glRotatef(8, 1, 0, 0);
    glRotatef(-24, 0, 1, 0);
    mill();
    glTranslatef(0, 2.3f, 0.85f);
    glRotatef((float)fmod(t * 36, 360), 0, 0, 1);
    glColor3f(0.25f, 0.27f, 0.32f);
    for (int i = 0; i < 4; i++) { /* the spars */
        glRectf(-0.03f, 0, 0.03f, 2);
        glRotatef(90, 0, 0, 1);
    }
    /* test: WINDMILL
     * glDrawArrays(GL_QUAD_STRIP) with 4 vertices for each sail. On A only
     * the spars turn. The tower's strips have two quads each. */
    static const GLfloat sail[4][4][2] = {{{0.03f, 0.4f}, {0.5f, 0.4f}, {0.03f, 1.95f}, {0.6f, 1.95f}},
                                          {{-0.4f, 0.03f}, {-0.4f, 0.5f}, {-1.95f, 0.03f}, {-1.95f, 0.6f}},
                                          {{-0.03f, -0.4f}, {-0.5f, -0.4f}, {-0.03f, -1.95f}, {-0.6f, -1.95f}},
                                          {{0.4f, -0.03f}, {0.4f, -0.5f}, {1.95f, -0.03f}, {1.95f, -0.6f}}};
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, sail);
    for (int i = 0; i < 4; i++) {
        glColor3f(i % 2 ? 0.95f : 0.90f, i % 2 ? 0.88f : 0.45f, i % 2 ? 0.70f : 0.25f);
        glDrawArrays(GL_QUAD_STRIP, 4 * i, 4);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    /* end test */
    if (check)
        ok[1] = warm(0.3f, 1.2f, 0);

    view(2, 0.32f, wall[0], wall[1]);
    glTranslatef(0, 0.18f, -6);
    window();
    /* test: BLINDS
     * glDrawElements(GL_QUAD_STRIP) with 4 indices for each slat of the
     * blinds, which open and close. On A there are none: the window is
     * always open. */
    static const GLubyte index[4] = {0, 1, 2, 3};
    float tilt = (40 + 35 * wave) * TAU / 360, y = 0.16f * cosf(tilt), z = 0.16f * sinf(tilt);
    glEnableClientState(GL_VERTEX_ARRAY);
    glColor3f(0.95f - 0.35f * z / 0.16f, 0.72f - 0.30f * z / 0.16f, 0.42f - 0.20f * z / 0.16f);
    for (int i = 0; i < SLATS; i++) {
        GLfloat mid = 0.3f * (i - SLATS / 2);
        GLfloat slat[4][3] = {{-1.72f, mid - y, z}, {1.72f, mid - y, z}, {-1.72f, mid + y, -z}, {1.72f, mid + y, -z}};
        glVertexPointer(3, GL_FLOAT, 0, slat);
        glDrawElements(GL_QUAD_STRIP, 4, GL_UNSIGNED_BYTE, index);
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    /* end test */
    if (check)
        ok[2] = warm(0, 0, 0);

    view(3, 0.30f, dusk[0], dusk[1]);
    glTranslatef(0, -1.15f, -6);
    /* test: 1 TO 5 QUADS
     * Five strips, with one quad more in each. A leaves out the first, and
     * draws the others right. */
    for (int s = 1; s <= 5; s++) {
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= s; k++) {
            float x = -2.1f + 0.72f * (s - 1) + 0.10f * k * wave;
            if (k % 2)
                glColor3f(0.95f, 0.45f, 0.15f);
            else
                glColor3f(1, 0.85f, 0.45f);
            glVertex2f(x, 0.5f * k);
            glVertex2f(x + 0.5f, 0.5f * k);
        }
        glEnd();
    }
    /* end test */
    if (check)
        ok[3] = warm(-1.85f, 0.2f, 0);

    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "CARDS");
    ab_label(PW + 8, PH + 8, "WINDMILL");
    ab_label(8, 8, "BLINDS");
    ab_label(PW + 8, 8, "1 TO 5 QUADS");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("single quads: cards %d, sails %d, slats %d, first strip %d (should be 1 1 1 1)",
              ok[0], ok[1], ok[2], ok[3]);
}
