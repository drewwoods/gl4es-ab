/* 17-auto-normal: the normals GL_AUTO_NORMAL gives an evaluated surface.
 *
 * With GL_AUTO_NORMAL enabled, an evaluator takes each vertex's normal from
 * the surface itself: the cross product of its two tangents. A computes the
 * cross product's y from the tangents' fourth component, which
 * GL_MAP2_VERTEX_3 doesn't have, so y is whatever was in memory: often 0,
 * and light from above is lost. Each panel is plain OpenGL between a "test:"
 * comment and "end test"; build.sh shows those blocks on the page. */
#include <math.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180

/* Control points, 16 patches each: a vase and a torus as cubic patches, and
 * the same torus as quadratic patches with weights, which make it exact. */
static GLfloat vase[16][4][4][3], torus[16][4][4][3], ratorus[16][3][3][4];

/* Turns a profile curve (n points x, y, w, in the right half plane) about
 * the y axis into four patches, one per quarter turn. arc is a quarter
 * circle of n points x, y, w. u runs around the axis and v along the
 * profile, so for a profile drawn upwards (tangent of u) x (tangent of v)
 * points out of the surface. */
static void revolve(int n, const GLfloat (*profile)[3], const GLfloat (*arc)[3],
                    int size, GLfloat *out)
{
    static const int turn[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; /* cos, sin */
    for (int q = 0; q < 4; q++)
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++, out += size) {
                float c = arc[i][0] * turn[q][0] - arc[i][1] * turn[q][1];
                float s = arc[i][0] * turn[q][1] + arc[i][1] * turn[q][0];
                out[0] = profile[j][0] * c;
                out[1] = profile[j][1] * arc[i][2];
                out[2] = -profile[j][0] * s;
                if (size == 4)
                    out[3] = profile[j][2] * arc[i][2];
            }
}

void demo_init(void)
{
    /* A quarter circle as a cubic (close to round) and as a quadratic with
     * weights (exactly round). */
    static const GLfloat cubic[4][3] = {
        {1, 0, 1}, {1, 0.5522847f, 1}, {0.5522847f, 1, 1}, {0, 1, 1}};
    static const GLfloat quadratic[3][3] = {
        {1, 0, 1}, {0.7071068f, 0.7071068f, 0.7071068f}, {0, 1, 1}};
    /* The vase's outline: foot, belly, neck, lip. */
    static const GLfloat outline[4][4][3] = {
        {{0.42f, -1.00f, 1}, {0.34f, -0.95f, 1}, {0.26f, -0.90f, 1}, {0.30f, -0.80f, 1}},
        {{0.30f, -0.80f, 1}, {0.42f, -0.50f, 1}, {0.78f, -0.45f, 1}, {0.78f, -0.05f, 1}},
        {{0.78f, -0.05f, 1}, {0.78f, 0.35f, 1}, {0.26f, 0.35f, 1}, {0.26f, 0.65f, 1}},
        {{0.26f, 0.65f, 1}, {0.26f, 0.80f, 1}, {0.36f, 0.92f, 1}, {0.48f, 0.95f, 1}}};
    GLfloat ring3[4][3], ring2[3][3];

    for (int k = 0; k < 4; k++) {
        /* The torus's ring: a circle of radius 0.35, 0.75 from the axis, one
         * quarter at a time. */
        float c = k == 0 ? 1 : k == 2 ? -1 : 0, s = k == 1 ? 1 : k == 3 ? -1 : 0;
        for (int j = 0; j < 4; j++) {
            ring3[j][0] = 0.75f + 0.35f * (cubic[j][0] * c - cubic[j][1] * s);
            ring3[j][1] = 0.35f * (cubic[j][0] * s + cubic[j][1] * c);
            ring3[j][2] = 1;
        }
        for (int j = 0; j < 3; j++) {
            float w = quadratic[j][2];
            ring2[j][0] = 0.75f * w + 0.35f * (quadratic[j][0] * c - quadratic[j][1] * s);
            ring2[j][1] = 0.35f * (quadratic[j][0] * s + quadratic[j][1] * c);
            ring2[j][2] = w;
        }
        revolve(4, outline[k], cubic, 3, &vase[4 * k][0][0][0]);
        revolve(4, (const GLfloat (*)[3])ring3, cubic, 3, &torus[4 * k][0][0][0]);
        revolve(3, (const GLfloat (*)[3])ring2, quadratic, 4, &ratorus[4 * k][0][0][0]);
    }
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its
 * viewport, a perspective view from 5 units away, and the default state for
 * drawing lit surfaces. */
static void panel(int p)
{
    int x = (p % 2) * PW, y = (p < 2) * PH;
    glViewport(x, y, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.28f * PW / PH, 0.28f * PW / PH, -0.28f, 0.28f, 1, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void light(GLenum l, float x, float y, float z, float r, float g, float b)
{
    glLightfv(l, GL_POSITION, (GLfloat[]){x, y, z, 0});
    glLightfv(l, GL_DIFFUSE, (GLfloat[]){r, g, b, 1});
    glEnable(l);
}

static void material(float r, float g, float b)
{
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, (GLfloat[]){r, g, b, 1});
}

void demo_draw(double t)
{
    static const GLfloat gray[4] = {0.2f, 0.2f, 0.2f, 1}, black[4] = {0, 0, 0, 1};
    float turn = (float)fmod(t * 30, 360);
    GLubyte px[4] = {0};

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, gray);

    /* test: VASE
     * Sixteen cubic patches, GL_MAP2_VERTEX_3, lit from above and a little
     * from the front: the shoulder and the foot are bright, the underside of
     * the belly dark. A shades it like a cylinder: the light changes around
     * the vase but not up and down it. */
    panel(0);
    light(GL_LIGHT0, 0.3f, 1, 0.5f, 1, 1, 1);
    material(0.35f, 0.70f, 0.90f);
    glTranslatef(0, 0, -5);
    glRotatef(20, 1, 0, 0);
    glRotatef(turn, 0, 1, 0);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_3);
    glMapGrid2f(8, 0, 1, 8, 0, 1);
    for (int i = 0; i < 16; i++) {
        glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, &vase[i][0][0][0]);
        glEvalMesh2(GL_FILL, 0, 8, 0, 8);
    }
    glDisable(GL_MAP2_VERTEX_3);
    glDisable(GL_AUTO_NORMAL);
    /* end test */

    /* test: RATIONAL TORUS
     * A torus of quadratic patches with weights, GL_MAP2_VERTEX_4, turning
     * under the same light: smoothly lit from above. These tangents do have
     * a fourth component, w, so A's y isn't random, only wrong: dark bands
     * and creases that turn with the torus. */
    panel(1);
    material(0.95f, 0.60f, 0.25f);
    glTranslatef(0, 0, -5);
    glRotatef(35, 1, 0, 0);
    glRotatef(turn, 0, 0, 1);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_4);
    glMapGrid2f(8, 0, 1, 8, 0, 1);
    for (int i = 0; i < 16; i++) {
        glMap2f(GL_MAP2_VERTEX_4, 0, 1, 4, 3, 0, 1, 12, 3, &ratorus[i][0][0][0]);
        glEvalMesh2(GL_FILL, 0, 8, 0, 8);
    }
    glDisable(GL_MAP2_VERTEX_4);
    glDisable(GL_AUTO_NORMAL);
    /* end test */

    /* test: WAVES
     * One cubic patch whose control points rise and fall, lit from straight
     * above: bright where it's level, darker on the slopes. Only the
     * normal's y catches this light, so A shows the ambient light alone. */
    panel(2);
    glTranslatef(0, 0.1f, -5);
    glRotatef(35, 1, 0, 0);
    light(GL_LIGHT0, 0, 1, 0, 1, 1, 1);
    material(0.40f, 0.85f, 0.50f);
    GLfloat sheet[4][4][3];
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            sheet[j][i][0] = -1.5f + i;
            sheet[j][i][1] = 0.9f * sinf((float)t * 6.2831853f / 4 + 2.1f * i + 1.3f * j);
            sheet[j][i][2] = 1.5f - j;
        }
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_3);
    glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, &sheet[0][0][0]);
    glMapGrid2f(24, 0, 1, 24, 0, 1);
    glEvalMesh2(GL_FILL, 0, 24, 0, 24);
    glDisable(GL_MAP2_VERTEX_3);
    glDisable(GL_AUTO_NORMAL);
    /* end test */

    /* test: X, Y, Z AS R, G, B
     * The normals as colors: a red light along x, a green one along y and a
     * blue one along z, on white, so each pixel is its normal. On A green,
     * the y, is missing or wrong. The square in the middle faces
     * (0, 0.6, 0.8): 0, 153, 204 in the status line. */
    panel(3);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, black);
    light(GL_LIGHT0, 1, 0, 0, 1, 0, 0);
    light(GL_LIGHT1, 0, 1, 0, 0, 1, 0);
    light(GL_LIGHT2, 0, 0, 1, 0, 0, 1);
    material(1, 1, 1);
    glTranslatef(0, 0, -5);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_3);
    glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 2, 0, 1, 6, 2,
            (GLfloat[]){-0.2f, -0.16f, 0.12f, 0.2f, -0.16f, 0.12f,
                        -0.2f, 0.16f, -0.12f, 0.2f, 0.16f, -0.12f});
    glMapGrid2f(1, 0, 1, 1, 0, 1);
    glEvalMesh2(GL_FILL, 0, 1, 0, 1);
    glRotatef(70, 1, 0, 0);
    glRotatef(turn, 0, 1, 0);
    glMapGrid2f(8, 0, 1, 8, 0, 1);
    for (int i = 0; i < 16; i++) {
        glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, &torus[i][0][0][0]);
        glEvalMesh2(GL_FILL, 0, 8, 0, 8);
    }
    glDisable(GL_MAP2_VERTEX_3);
    glDisable(GL_AUTO_NORMAL);
    /* end test */
    glReadPixels(PW + PW / 2, PH / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);

    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHT2);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "VASE");
    ab_label(PW + 8, PH + 8, "RATIONAL TORUS");
    ab_label(8, 8, "WAVES");
    ab_label(PW + 8, 8, "X, Y, Z AS R, G, B");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("normal of the square, as RGB: %d %d %d (should be 0 153 204)", px[0], px[1], px[2]);
}
