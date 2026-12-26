/* 20-byte-normals: normals from glNormalPointer in integer types.
 *
 * GL maps integer normals to [-1, 1]: 127 as a GL_BYTE means 1. A passes them
 * on as they are, so a byte normal is 127 long, a short one 32767. The four
 * panels draw one knot and differ only in the type of its normals, so they
 * should look alike. Each panel is plain OpenGL between a "test:" comment and
 * "end test"; build.sh shows those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define RINGS 200 /* along the knot */
#define SIDES 16  /* around its tube */
#define VERTS ((RINGS + 1) * (SIDES + 1))
#define PI 3.14159265f

/* The knot, with the same normals in four types. Bytes and shorts have a
 * fourth, unused value, which keeps each normal on a 4 byte boundary. */
static GLfloat position[VERTS][3], normal_f[VERTS][3];
static GLbyte normal_b[VERTS][4];
static GLshort normal_s[VERTS][4];
static GLint normal_i[VERTS][3];
static GLushort index[RINGS * SIDES * 6];

static void cross(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static void unit(float v[3])
{
    float len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    v[0] /= len, v[1] /= len, v[2] /= len;
}

/* The knot's center line at u: three times around a ring's tube while going
 * twice around the ring. */
static void center(float u, float c[3])
{
    float r = 1 + 0.45f * cosf(3 * u);
    c[0] = r * cosf(2 * u), c[1] = r * sinf(2 * u), c[2] = 0.45f * sinf(3 * u);
}

static void vertex(int v, float u, float a)
{
    float c[3], ahead[3], along[3], side[3], out[3];
    float ring[3] = {cosf(3 * u) * cosf(2 * u), cosf(3 * u) * sinf(2 * u), sinf(3 * u)};
    center(u, c);
    center(u + 0.001f, ahead);
    for (int k = 0; k < 3; k++)
        along[k] = ahead[k] - c[k];
    unit(along);
    cross(along, ring, side);
    unit(side);
    cross(side, along, out);
    for (int k = 0; k < 3; k++) {
        float n = cosf(a) * out[k] + sinf(a) * side[k];
        position[v][k] = c[k] + 0.21f * n;
        normal_f[v][k] = n;
        normal_b[v][k] = (GLbyte)lrintf(n * 127);
        normal_s[v][k] = (GLshort)lrintf(n * 32767);
        normal_i[v][k] = (GLint)(n * 2147483000.0);
    }
}

void demo_init(void)
{
    GLushort *i = index;
    for (int r = 0; r <= RINGS; r++)
        for (int s = 0; s <= SIDES; s++)
            vertex(r * (SIDES + 1) + s, 2 * PI * r / RINGS, 2 * PI * s / SIDES);
    for (int r = 0; r < RINGS; r++)
        for (int s = 0; s < SIDES; s++) {
            int a = r * (SIDES + 1) + s, b = a + SIDES + 1;
            const int quad[6] = {a, a + 1, b + 1, a, b + 1, b};
            for (int k = 0; k < 6; k++)
                *i++ = (GLushort)quad[k];
        }
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its viewport,
 * and a view of the turning knot. */
static void panel(int p, float turn)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.32f * PW / PH, 0.32f * PW / PH, -0.32f, 0.32f, 1, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, 0.05f, -5.6f);
    glRotatef(25, 1, 0, 0);
    glRotatef(turn, 0, 1, 0);
}

/* A column of pixels down the middle of panel p. */
static void column(int p, GLubyte px[PH][4])
{
    glReadPixels((p % 2) * PW + PW / 2 - 20, (p < 2) * PH, 1, PH, GL_RGBA, GL_UNSIGNED_BYTE, px);
}

void demo_draw(double t)
{
    static const GLfloat sun[4] = {-0.5f, 0.7f, 0.6f, 0}, white[4] = {1, 1, 1, 1};
    static const GLfloat brass[4] = {0.72f, 0.50f, 0.18f, 1}, shade[4] = {0.16f, 0.10f, 0.08f, 1};
    static const GLfloat shine[4] = {0.28f, 0.28f, 0.22f, 1};
    float turn = (float)fmod(t * 24, 360);
    GLubyte px[4][PH][4];
    int off[4] = {0, 0, 0, 0};

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glLightfv(GL_LIGHT0, GL_POSITION, sun);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, white);
    glLightfv(GL_LIGHT0, GL_SPECULAR, white);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, white);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, shade);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, brass);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, shine);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, position);

    /* test: GL_FLOAT
     * The reference: normals of length 1, as floats. Right on both sides. */
    panel(0, turn);
    glNormalPointer(GL_FLOAT, 0, normal_f);
    glDrawElements(GL_TRIANGLES, RINGS * SIDES * 6, GL_UNSIGNED_SHORT, index);
    /* end test */

    /* test: GL_BYTE
     * The same normals times 127, as bytes. On A they're 127 long, so all
     * that faces the light at all is lit in full: no shading, a hard edge. */
    panel(1, turn);
    glNormalPointer(GL_BYTE, 4, normal_b);
    glDrawElements(GL_TRIANGLES, RINGS * SIDES * 6, GL_UNSIGNED_SHORT, index);
    /* end test */

    /* test: GL_SHORT
     * Times 32767, as shorts. The same on A. */
    panel(2, turn);
    glNormalPointer(GL_SHORT, 8, normal_s);
    glDrawElements(GL_TRIANGLES, RINGS * SIDES * 6, GL_UNSIGNED_SHORT, index);
    /* end test */

    /* test: GL_INT
     * Times 2147483647, as ints. The same on A. */
    panel(3, turn);
    glNormalPointer(GL_INT, 0, normal_i);
    glDrawElements(GL_TRIANGLES, RINGS * SIDES * 6, GL_UNSIGNED_SHORT, index);
    /* end test */

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);

    for (int p = 0; p < 4; p++) {
        column(p, px[p]);
        for (int i = 0; i < PH; i++)
            for (int k = 0; k < 3; k++) {
                int d = abs(px[p][i][k] - px[0][i][k]);
                off[p] = d > off[p] ? d : off[p];
            }
    }

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "GL FLOAT");
    ab_label(PW + 8, PH + 8, "GL BYTE");
    ab_label(8, 9, "GL SHORT");
    ab_label(PW + 8, 9, "GL INT");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("largest difference from the float panel, of 255: byte %d, short %d, int %d (should be about 0)",
              off[1], off[2], off[3]);
}
