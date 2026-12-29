/* 28-list-quads: quads in display lists.
 *
 * gl4es draws quads as triangles with indices. In a display list A put those
 * indices in a buffer but left the vertices from glBegin in client memory,
 * which Emscripten can't draw: nothing appeared. Natively A is right. Each
 * panel is plain OpenGL between a "test:" comment and "end test"; build.sh
 * shows those blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define TAU 6.2831853f
#define TOWER 3.4f      /* height of the tower in the middle of the city */
#define SLICES 36       /* of the ball */
#define STACKS 18
#define CHECK_EVERY 240 /* frames between checks: reading pixels takes time */

static GLuint city, box, lid, gear[3], ball, planks;

/* A wall or roof of the city, seen from outside: a and b are two opposite
 * corners, and up is 0 for a roof. */
static void wall(const float a[3], const float b[3], int up)
{
    glVertex3f(a[0], a[1], a[2]);
    glVertex3f(b[0], up ? a[1] : b[1], up ? b[2] : a[2]);
    glVertex3f(b[0], b[1], b[2]);
    glVertex3f(a[0], up ? b[1] : a[1], up ? a[2] : b[2]);
}

/* A building of half width w and height h at x, z, with its windows. */
static void building(float x, float z, float w, float h, const float color[3], unsigned seed)
{
    static const float light[4] = {1, 0.75f, 0.45f, 0.6f};
    static const int out[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}}; /* the way each side faces */
    int rows = (int)(h / 0.3f);
    for (int s = 0; s < 4; s++) {
        float nx = out[s][0], nz = out[s][1], tx = nz, tz = -nx; /* outwards, and to the right */
        glColor3f(color[0] * light[s], color[1] * light[s], color[2] * light[s]);
        wall((float[]){x + w * (nx - tx), 0, z + w * (nz - tz)}, (float[]){x + w * (nx + tx), h, z + w * (nz + tz)}, 1);
        for (int r = 0; r < rows; r++)
            for (int c = -1; c <= 1; c++) {
                float d = w + 0.01f, u0 = (c * 0.6f - 0.18f) * w, u1 = (c * 0.6f + 0.18f) * w, y = 0.12f + 0.3f * r;
                seed = seed * 1103515245u + 12345u;
                if ((seed >> 16) % 5 < 2)
                    glColor3f(1, 0.85f, 0.45f);
                else
                    glColor3f(0.10f, 0.12f, 0.20f);
                wall((float[]){x + d * nx + u0 * tx, y, z + d * nz + u0 * tz},
                     (float[]){x + d * nx + u1 * tx, y + 0.15f, z + d * nz + u1 * tz}, 1);
            }
    }
    glColor3f(color[0] * 0.8f, color[1] * 0.8f, color[2] * 0.8f);
    wall((float[]){x - w, h, z + w}, (float[]){x + w, h, z - w}, 0);
}

/* A gear about the z axis. Its rings are strips; its teeth are quads that
 * share one glBegin: front, back, and the edge around them. */
static void make_gear(float inner, float outer, float width, int teeth, float r, float g, float b)
{
    float r1 = outer - 0.35f, r2 = outer + 0.35f, da = TAU / teeth / 4, z = width / 2;
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, (GLfloat[]){r, g, b, 1});
    for (int side = 1; side >= -1; side -= 2) {
        glNormal3f(0, 0, side);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= teeth * 2; i++) {
            float a = side * (i / 2 * 4 + i % 2 * 3) * da;
            glVertex3f(inner * cosf(a), inner * sinf(a), side * z);
            glVertex3f(r1 * cosf(a), r1 * sinf(a), side * z);
        }
        glEnd();
    }
    glBegin(GL_QUADS);
    for (int i = 0; i < teeth; i++) {
        /* the edge of a tooth, and of the gap after it */
        float a = 4 * i * da, p[5][2] = {{r1 * cosf(a), r1 * sinf(a)},
                                         {r2 * cosf(a + da), r2 * sinf(a + da)},
                                         {r2 * cosf(a + 2 * da), r2 * sinf(a + 2 * da)},
                                         {r1 * cosf(a + 3 * da), r1 * sinf(a + 3 * da)},
                                         {r1 * cosf(a + 4 * da), r1 * sinf(a + 4 * da)}};
        glNormal3f(0, 0, 1);
        for (int k = 0; k < 4; k++)
            glVertex3f(p[k][0], p[k][1], z);
        glNormal3f(0, 0, -1);
        for (int k = 3; k >= 0; k--)
            glVertex3f(p[k][0], p[k][1], -z);
        for (int k = 0; k < 4; k++) {
            glNormal3f(p[k + 1][1] - p[k][1], p[k][0] - p[k + 1][0], 0);
            glVertex3f(p[k][0], p[k][1], z);
            glVertex3f(p[k][0], p[k][1], -z);
            glVertex3f(p[k + 1][0], p[k + 1][1], -z);
            glVertex3f(p[k + 1][0], p[k + 1][1], z);
        }
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= teeth * 2; i++) {
        float a = -(i / 2 * 4 + i % 2 * 3) * da;
        glNormal3f(-cosf(a), -sinf(a), 0);
        glVertex3f(inner * cosf(a), inner * sinf(a), z);
        glVertex3f(inner * cosf(a), inner * sinf(a), -z);
    }
    glEnd();
}

/* The ball's corners: position and normal are the same. */
static GLfloat ball_v[SLICES * STACKS * 4][3], ball_c[SLICES * STACKS * 4][3];

static void make_ball(void)
{
    static const GLfloat color[3][3] = {{0.90f, 0.25f, 0.15f}, {1, 0.90f, 0.70f}, {0.95f, 0.65f, 0.10f}};
    int n = 0;
    for (int s = 0; s < SLICES; s++)
        for (int k = 0; k < STACKS; k++)
            for (int c = 0; c < 4; c++, n++) {
                float lon = TAU * (s + (c == 1 || c == 2)) / SLICES, lat = TAU / 2 * ((float)(k + (c > 1)) / STACKS - 0.5f);
                ball_v[n][0] = cosf(lat) * sinf(lon);
                ball_v[n][1] = sinf(lat);
                ball_v[n][2] = cosf(lat) * cosf(lon);
                for (int i = 0; i < 3; i++)
                    ball_c[n][i] = color[s / 6 % 3][i];
            }
}

static void make_planks(void)
{
    static GLubyte px[64][64][3];
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            int frame = x < 8 || x > 55 || y < 8 || y > 55, brace = abs(x - y) < 5;
            int seam = !frame && !brace && x % 12 == 7, edge = x == 8 || x == 55 || y == 8 || y == 55;
            int v = seam || edge ? 95 : (frame || brace ? 235 : 185) - (x * 7 + y / 9 * 13) % 17;
            px[y][x][0] = v;
            px[y][x][1] = v * 3 / 4;
            px[y][x][2] = v * 2 / 5;
        }
    glGenTextures(1, &planks);
    glBindTexture(GL_TEXTURE_2D, planks);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
}

/* The four sides and the bottom of the unit cube; its top is the lid. */
static const signed char side[5][4][3] = {{{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},
                                          {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
                                          {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},
                                          {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
                                          {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}},
                         top[4][3] = {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}};

static void corner(const signed char v[3], int c)
{
    glTexCoord2f(c == 1 || c == 2, c > 1);
    glVertex3f(v[0], v[1], v[2]);
}

void demo_init(void)
{
    city = glGenLists(1);
    box = glGenLists(1);
    lid = glGenLists(1);
    gear[0] = glGenLists(3);
    gear[1] = gear[0] + 1;
    gear[2] = gear[0] + 2;
    ball = glGenLists(1);
    make_planks();
    make_ball();

    /* test: CITY
     * All walls, roofs and windows of a city in one glBegin(GL_QUADS), in a
     * display list. On A the ground is empty. */
    glNewList(city, GL_COMPILE);
    glBegin(GL_QUADS);
    for (int i = -3; i <= 3; i++)
        for (int j = -3; j <= 3; j++) {
            unsigned r = (i + 3) * 37 + (j + 3) * 101 + 11;
            float shade = 0.35f + r * r % 5 * 0.06f, h = 0.5f + r * r % 7 * 0.25f;
            if (i || j)
                building(i, j, 0.32f, h, (float[]){shade, shade * 1.05f, shade * 1.25f}, r);
        }
    building(0, 0, 0.4f, TOWER, (float[]){0.80f, 0.45f, 0.35f}, 7);
    glEnd();
    glEndList();
    /* drawn with glCallList(city) */
    /* end test */

    /* test: CRATES
     * One list has a crate's sides and bottom, five quads. Another has the
     * lid, a single quad. On A only the lids are left. */
    glNewList(box, GL_COMPILE);
    glBegin(GL_QUADS);
    for (int f = 0; f < 5; f++)
        for (int c = 0; c < 4; c++)
            corner(side[f][c], c); /* glTexCoord2f, glVertex3f */
    glEnd();
    glEndList();
    glNewList(lid, GL_COMPILE);
    glBegin(GL_QUADS);
    for (int c = 0; c < 4; c++)
        corner(top[c], c);
    glEnd();
    glEndList();
    /* for each crate: glCallList(box); glCallList(lid); */
    /* end test */

    /* test: GEARS
     * A list for each gear. The rings are quad strips, the teeth quads. On A
     * the gears have no teeth. */
    glNewList(gear[0], GL_COMPILE);
    make_gear(1, 4, 1, 20, 0.85f, 0.20f, 0.10f);
    glEndList();
    glNewList(gear[1], GL_COMPILE);
    make_gear(0.5f, 2, 2, 10, 0.15f, 0.70f, 0.30f);
    glEndList();
    glNewList(gear[2], GL_COMPILE);
    make_gear(1.3f, 2, 0.5f, 10, 0.30f, 0.40f, 0.95f);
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
 * What the panels draw is, their backgrounds aren't. */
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

void demo_draw(double t)
{
    static const float night[2][3] = {{0.16f, 0.14f, 0.32f}, {0.02f, 0.03f, 0.10f}}, shed[2][3] = {{0.20f, 0.24f, 0.30f}, {0.08f, 0.10f, 0.14f}},
                       lab[2][3] = {{0.10f, 0.13f, 0.18f}, {0.03f, 0.04f, 0.07f}}, sea[2][3] = {{0.20f, 0.45f, 0.60f}, {0.06f, 0.16f, 0.30f}};
    static int frame, ok[4];
    int check = frame++ % CHECK_EVERY == 0;
    float turn = (float)fmod(t * 36, 360);

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);

    view(0, 0.42f, night[0], night[1]);
    glTranslatef(0, -1.35f, -9.5f);
    glRotatef(24, 1, 0, 0);
    glRotatef(turn / 2, 0, 1, 0);
    glColor3f(0.09f, 0.10f, 0.13f);
    glBegin(GL_QUADS);
    wall((float[]){-3.6f, 0, 3.6f}, (float[]){3.6f, 0, -3.6f}, 0);
    glEnd();
    glCallList(city);
    if (check)
        ok[0] = warm(0, TOWER - 0.1f, 0);

    view(1, 0.42f, shed[0], shed[1]);
    glTranslatef(0.2f, 0, -9.5f);
    glRotatef(22, 1, 0, 0);
    glRotatef(35 * sinf((float)t * TAU / 10), 0, 1, 0);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planks);
    for (int row = 0; row < 3; row++)
        for (int i = 0; i <= row; i++) {
            static const float tint[3][3] = {{1, 0.65f, 0.55f}, {1, 0.90f, 0.60f}, {1, 1, 0.90f}};
            glPushMatrix();
            glTranslatef(2.2f * i - 1.1f * row, 2.1f - 1.75f * row, 0);
            glScalef(0.8f, 0.8f, 0.8f);
            glColor3fv(tint[row]);
            glCallList(box);
            glColor3f(1, 0.95f, 0.80f);
            glCallList(lid);
            if (check && row == 1 && i == 0)
                ok[1] = warm(0, 0, 1);
            glPopMatrix();
        }
    glDisable(GL_TEXTURE_2D);

    view(2, 0.21f, lab[0], lab[1]);
    glTranslatef(1, 0.3f, -40);
    glRotatef(20, 1, 0, 0);
    glRotatef(30, 0, 1, 0);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);
    glLightfv(GL_LIGHT0, GL_POSITION, (GLfloat[]){5, 5, 10, 0});
    for (int i = 0; i < 3; i++) {
        static const float at[3][2] = {{-3, -2}, {3.1f, -2}, {-3.1f, 4.2f}};
        glPushMatrix();
        glTranslatef(at[i][0], at[i][1], 0);
        glRotatef(i ? -2 * turn - (i == 1 ? 9 : 25) : turn, 0, 0, 1);
        glCallList(gear[i]);
        if (check && i == 0)
            ok[2] = warm(4 * cosf(TAU * 1.5f / 80), 4 * sinf(TAU * 1.5f / 80), 0.5f);
        glPopMatrix();
    }
    glDisable(GL_LIGHTING);

    static int compiled;
    view(3, 0.30f, sea[0], sea[1]);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glDisable(GL_CULL_FACE); /* GL_POINT shows the back of the ball too */
    glPointSize(2);
    /* test: POINTS, THEN FILLED
     * A ball from glDrawArrays(GL_QUADS) in a list, called twice: first with
     * glPolygonMode(GL_POINT), then filled. Such lists have their vertices in
     * a buffer, but not if points come first. A draws neither ball. */
    if (!compiled++) {
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, ball_v);
        glNormalPointer(GL_FLOAT, 0, ball_v);
        glColorPointer(3, GL_FLOAT, 0, ball_c);
        glNewList(ball, GL_COMPILE);
        glDrawArrays(GL_QUADS, 0, SLICES * STACKS * 4);
        glEndList();
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
    }
    for (int i = 0; i < 2; i++) {
        glLoadIdentity();
        glTranslatef(i ? 1.15f : -1.15f, 0.1f, -5.5f);
        glRotatef(25, 1, 0, 0.5f);
        glRotatef(turn, 0, 1, 0);
        glPolygonMode(GL_FRONT_AND_BACK, i ? GL_FILL : GL_POINT);
        glCallList(ball);
    }
    /* end test */
    if (check)
        ok[3] = warm(0, 0, 0);
    glPointSize(1);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_NORMALIZE);
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "CITY");
    ab_label(PW + 8, PH + 8, "CRATES");
    ab_label(8, 8, "GEARS");
    ab_label(PW + 8, 8, "POINTS, THEN FILLED");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("quads in each panel: city %d, crates %d, gear teeth %d, ball %d (should be 1 1 1 1)",
              ok[0], ok[1], ok[2], ok[3]);
}
