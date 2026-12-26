/* 16-eval-lists: evaluated surfaces drawn from display lists.
 *
 * glEvalMesh2 in a list has to use the maps, grid and enables of the moment
 * the list is called. A walked the grid while the list was compiled instead,
 * and glMap2 in a list changed the current map right away. Each panel is
 * plain OpenGL between a "test:" comment and "end test"; build.sh shows
 * those blocks on the page. */
#include <math.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define TAU 6.2831853f

static GLuint train, wheel, cloth, pennant, lamp;

/* A quarter turn's control points, close to a circle. */
static const GLfloat arc[4][2] = {{1, 0}, {1, 0.5523f}, {0.5523f, 1}, {0, 1}};

/* Turns a profile curve about the x axis: four patches, one per quarter
 * turn. The profile's four control points are x and radius; normal has the
 * surface's normal at each, along x and outwards. */
static void lathe(const GLfloat (*profile)[2], const GLfloat (*normal)[2])
{
    static const int turn[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; /* cos, sin */
    GLfloat v[4][4][3], n[4][4][3];
    for (int q = 0; q < 4; q++) {
        for (int j = 0; j < 4; j++)
            for (int i = 0; i < 4; i++) {
                float c = arc[j][0] * turn[q][0] - arc[j][1] * turn[q][1];
                float s = arc[j][0] * turn[q][1] + arc[j][1] * turn[q][0];
                v[j][i][0] = profile[i][0];
                v[j][i][1] = profile[i][1] * c;
                v[j][i][2] = profile[i][1] * s;
                n[j][i][0] = normal[i][0];
                n[j][i][1] = normal[i][1] * c;
                n[j][i][2] = normal[i][1] * s;
            }
        glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, &v[0][0][0]);
        glMap2f(GL_MAP2_NORMAL, 0, 1, 3, 4, 0, 1, 12, 4, &n[0][0][0]);
        glEvalMesh2(GL_FILL, 0, 6, 0, 6);
    }
}

/* A tube of radius r from x0 to x1. */
static void tube(float x0, float x1, float r)
{
    GLfloat p[4][2] = {{x0, r}, {x0 + (x1 - x0) / 3, r}, {x1 - (x1 - x0) / 3, r}, {x1, r}};
    static const GLfloat n[4][2] = {{0, 1}, {0, 1}, {0, 1}, {0, 1}};
    lathe(p, n);
}

static void color(float r, float g, float b)
{
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, (GLfloat[]){r, g, b, 1});
}

/* The front, back, right, left and top of a box from -z to z. Each face has
 * its own glBegin: in Chrome, both sides lose quads that share one in a
 * list, a bug of its own (see README.md). */
static void box(float x0, float x1, float y0, float y1, float z)
{
    const GLfloat n[5][3] = {{0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}},
                  v[5][4][3] = {{{x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}},
                                {{x1, y0, -z}, {x0, y0, -z}, {x0, y1, -z}, {x1, y1, -z}},
                                {{x1, y0, z}, {x1, y0, -z}, {x1, y1, -z}, {x1, y1, z}},
                                {{x0, y0, -z}, {x0, y0, z}, {x0, y1, z}, {x0, y1, -z}},
                                {{x0, y1, z}, {x1, y1, z}, {x1, y1, -z}, {x0, y1, -z}}};
    for (int f = 0; f < 5; f++) {
        glBegin(GL_QUADS);
        glNormal3fv(n[f]);
        for (int i = 0; i < 4; i++)
            glVertex3fv(v[f][i]);
        glEnd();
    }
}

/* Control points and colors of flag i at time s: waves run along it, and it
 * darkens where it slopes down. */
static void flag(int i, float s, GLfloat net[4][4][3], GLfloat shade[4][4][4])
{
    static const GLfloat colors[3][3] = {{0.95f, 0.55f, 0.25f}, {0.25f, 0.75f, 0.65f}, {0.65f, 0.50f, 0.90f}};
    for (int j = 0; j < 4; j++)
        for (int k = 0; k < 4; k++) {
            float wave = s * TAU / 2 - 1.6f * k + 2 * i, light = 0.85f + 0.25f * cosf(wave) * (k > 0);
            net[j][k][0] = -1.74f + 1.25f * i + 0.36f * k;
            net[j][k][1] = 0.45f - 0.35f * i + 0.23f * j + 0.10f * k * sinf(wave);
            net[j][k][2] = 0;
            for (int c = 0; c < 3; c++)
                shade[j][k][c] = colors[i][c] * light;
            shade[j][k][3] = 1;
        }
}

/* The lamp's net: one patch whose four edges are quarter circles. */
static const GLfloat disc[4][4][3] = {
    {{-0.7071f, -0.7071f, 0}, {-0.3166f, -1.0976f, 0}, {0.3166f, -1.0976f, 0}, {0.7071f, -0.7071f, 0}},
    {{-1.0976f, -0.3166f, 0}, {-0.35f, -0.35f, 0}, {0.35f, -0.35f, 0}, {1.0976f, -0.3166f, 0}},
    {{-1.0976f, 0.3166f, 0}, {-0.35f, 0.35f, 0}, {0.35f, 0.35f, 0}, {1.0976f, 0.3166f, 0}},
    {{-0.7071f, 0.7071f, 0}, {-0.3166f, 1.0976f, 0}, {0.3166f, 1.0976f, 0}, {0.7071f, 0.7071f, 0}}};

static void map_vertices(const GLfloat *net)
{
    glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, net);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its
 * viewport and a view 4 units wide and 3 high. */
static void panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-2, 2, -1.5f, 1.5f, -4, 4);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* The pixel at x, y of a panel's view. */
static void pixel(int p, float x, float y, GLubyte *px)
{
    glReadPixels((p % 2) * PW + (int)((x + 2) * PW / 4), (p < 2) * PH + (int)((y + 1.5f) * PH / 3),
                 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
}

void demo_init(void)
{
    static const GLfloat nose[4][2] = {{0.95f, 0.36f}, {1.1f, 0.36f}, {1.15f, 0.25f}, {1.15f, 0}},
                         nose_n[4][2] = {{0, 1}, {0.4f, 1}, {1, 0.3f}, {1, 0}},
                         stack[4][2] = {{0.3f, 0.10f}, {0.5f, 0.10f}, {0.65f, 0.10f}, {0.8f, 0.20f}},
                         stack_n[4][2] = {{0, 1}, {0, 1}, {-0.4f, 1}, {-0.6f, 0.8f}},
                         dome[4][2] = {{0.3f, 0.17f}, {0.45f, 0.17f}, {0.55f, 0.14f}, {0.55f, 0}},
                         dome_n[4][2] = {{0, 1}, {0.2f, 1}, {1, 0.4f}, {1, 0}},
                         tire[4][2] = {{-0.07f, 0.27f}, {-0.07f, 0.35f}, {0.07f, 0.35f}, {0.07f, 0.27f}},
                         tire_n[4][2] = {{-1, 0.2f}, {-0.6f, 1}, {0.6f, 1}, {1, 0.2f}};

    train = glGenLists(1);
    wheel = glGenLists(1);
    cloth = glGenLists(1);
    pennant = glGenLists(1);
    lamp = glGenLists(1);

    /* test: TRAIN
     * A steam engine in a display list. Its boxes are quads. Its boiler,
     * chimney, dome and cab roof are evaluated, with their maps defined and
     * enabled inside the list, and so are the wheels' tires, in a list of
     * their own. On A only the boxes and spokes are left. */
    glNewList(train, GL_COMPILE);
    color(0.75f, 0.20f, 0.18f);
    box(-1.25f, 1.05f, -0.45f, -0.30f, 0.30f); /* frame */
    box(-1.15f, -0.45f, -0.30f, 0.45f, 0.38f); /* cab */
    glEnable(GL_MAP2_VERTEX_3);
    glEnable(GL_MAP2_NORMAL);
    glMapGrid2f(6, 0, 1, 6, 0, 1);
    color(0.25f, 0.55f, 0.35f);
    tube(-0.45f, 0.95f, 0.36f); /* boiler */
    lathe(nose, nose_n);
    glPushMatrix();
    glRotatef(90, 0, 0, 1); /* the x axis up */
    color(0.85f, 0.65f, 0.25f);
    glTranslatef(0, -0.10f, 0);
    lathe(dome, dome_n);
    color(0.30f, 0.30f, 0.34f);
    glTranslatef(0, -0.65f, 0);
    lathe(stack, stack_n);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0, 0.45f, 0);
    glScalef(1, 0.45f, 1);
    tube(-1.25f, -0.35f, 0.45f); /* roof */
    glPopMatrix();
    glDisable(GL_MAP2_NORMAL);
    glDisable(GL_MAP2_VERTEX_3);
    glEndList();

    glNewList(wheel, GL_COMPILE);
    color(0.90f, 0.75f, 0.35f);
    for (int i = 0; i < 3; i++) {
        glRotatef(60, 0, 0, 1);
        box(-0.27f, 0.27f, -0.025f, 0.025f, 0.03f);
    }
    glRotatef(90, 0, 1, 0); /* the axle along z */
    glEnable(GL_MAP2_VERTEX_3);
    glEnable(GL_MAP2_NORMAL);
    glMapGrid2f(6, 0, 1, 6, 0, 1);
    lathe(tire, tire_n);
    glDisable(GL_MAP2_NORMAL);
    glDisable(GL_MAP2_VERTEX_3);
    glEndList();
    /* end test */
}

void demo_draw(double t)
{
    static const float wheels[3] = {-0.80f, -0.05f, 0.70f};
    float s = (float)t;
    int ok[4];
    GLubyte px[4] = {0};

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.10f, 0.11f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* The train, on a track that runs by. */
    panel(0);
    glColor3f(0.45f, 0.36f, 0.28f);
    for (int i = -6; i <= 6; i++) {
        float x = i * 0.4f - fmodf(s * 0.8f, 0.4f);
        glRectf(x, -1.08f, x + 0.2f, -1.00f);
    }
    glColor3f(0.55f, 0.57f, 0.62f);
    glRectf(-2, -1.00f, 2, -0.95f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, (GLfloat[]){0.2f, 0.8f, 0.7f, 0});
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, (GLfloat[]){0.35f, 0.35f, 0.35f, 1});
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 1);
    glTranslatef(0, 0.02f * fabsf(sinf(s * TAU)), 0);
    glRotatef(8, 1, 0, 0);
    glRotatef(-25 + 10 * sinf(s * TAU / 12), 0, 1, 0);
    glCallList(train);
    for (int i = 0; i < 6; i++) {
        glPushMatrix();
        glTranslatef(wheels[i % 3], -0.60f, i < 3 ? 0.38f : -0.38f);
        glRotatef(-s * 0.8f / 0.35f * 360 / TAU, 0, 0, 1);
        glCallList(wheel);
        glPopMatrix();
    }
    glDisable(GL_LIGHTING);
    glDisable(GL_NORMALIZE);
    glDisable(GL_DEPTH_TEST);
    pixel(0, 0.15f, 0, px);
    ok[0] = px[1] > px[0] + 10 && px[1] > px[2] + 10;

    /* Three poles. */
    panel(1);
    glColor3f(0.55f, 0.57f, 0.62f);
    for (int i = 0; i < 3; i++)
        glRectf(-1.79f + 1.25f * i, -1.1f, -1.74f + 1.25f * i, 1.15f - 0.35f * i);

    /* test: ONE MESH, 3 FLAGS
     * A list with nothing but a glEvalMesh2, called for each flag with that
     * flag's control points and colors as the current maps. They're enabled
     * after the list is compiled, so on A the list is empty: just poles. */
    glNewList(cloth, GL_COMPILE);
    glEvalMesh2(GL_FILL, 0, 12, 0, 6);
    glEndList();
    glMapGrid2f(12, 0, 1, 6, 0, 1);
    glEnable(GL_MAP2_VERTEX_3);
    glEnable(GL_MAP2_COLOR_4);
    for (int i = 0; i < 3; i++) {
        GLfloat net[4][4][3], shade[4][4][4];
        flag(i, s, net, shade);
        glMap2f(GL_MAP2_VERTEX_3, 0, 1, 3, 4, 0, 1, 12, 4, &net[0][0][0]);
        glMap2f(GL_MAP2_COLOR_4, 0, 1, 4, 4, 0, 1, 16, 4, &shade[0][0][0]);
        glCallList(cloth);
    }
    glDisable(GL_MAP2_COLOR_4);
    glDisable(GL_MAP2_VERTEX_3);
    /* end test */
    pixel(1, 0, 0.45f, px);
    ok[1] = px[1] > px[0] + 40;

    /* A boat, rocking on the water. */
    panel(2);
    glTranslatef(0, 0.03f * sinf(s * TAU / 2), 0);
    glRotatef(3 * sinf(s * TAU / 4), 0, 0, 1);
    glColor3f(0.62f, 0.40f, 0.25f);
    glRectf(-0.23f, -0.7f, -0.17f, 1.15f);
    glBegin(GL_QUADS);
    glVertex2f(-1.2f, -0.65f), glVertex2f(-0.8f, -1.1f), glVertex2f(0.8f, -1.1f), glVertex2f(1.2f, -0.65f);
    glEnd();
    GLfloat sail[4][4][3], streamer[4][4][3];
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            float u = i / 3.f, v = j / 3.f;
            sail[j][i][0] = -0.12f + u * (1.15f - v) + 0.35f * v * (1 - v) * u;
            sail[j][i][1] = -0.5f + 1.45f * v - 0.1f * u * (1 - u);
            sail[j][i][2] = 0;
            streamer[j][i][0] = -0.23f - 0.8f * u;
            streamer[j][i][1] = 1.0f + 0.25f * (v - 0.5f) * (1.1f - u) + 0.16f * u * sinf(s * TAU - 4 * u);
            streamer[j][i][2] = 0;
        }

    /* test: COMPILED ONLY
     * The current map is the sail. Then a list is compiled that defines
     * another one, the red pennant, and it's called once the striped sail is
     * drawn. Compiling mustn't change the current map, but on A it does: the
     * stripes are drawn in the pennant's shape, hidden under it, and there's
     * no sail. */
    glMapGrid2f(12, 0, 1, 12, 0, 1);
    glEnable(GL_MAP2_VERTEX_3);
    map_vertices(&sail[0][0][0]);
    glNewList(pennant, GL_COMPILE);
    map_vertices(&streamer[0][0][0]);
    glEvalMesh2(GL_FILL, 0, 12, 0, 12);
    glEndList();
    for (int j = 0; j < 12; j += 2) {
        if (j % 4)
            glColor3f(0.35f, 0.60f, 0.85f);
        else
            glColor3f(0.92f, 0.90f, 0.84f);
        glEvalMesh2(GL_FILL, 0, 12, j, j + 2);
    }
    glColor3f(0.90f, 0.30f, 0.25f);
    glCallList(pennant);
    glDisable(GL_MAP2_VERTEX_3);
    /* end test */
    glLoadIdentity();
    glColor3f(0.16f, 0.32f, 0.50f);
    glRectf(-2, -1.5f, 2, -0.95f);
    pixel(2, 0.3f, -0.1f, px);
    ok[2] = px[2] > 150;

    /* A signal with three lamps, all dark. */
    static const GLfloat lamps[3][3] = {{0.95f, 0.25f, 0.20f}, {0.98f, 0.75f, 0.20f}, {0.30f, 0.85f, 0.45f}};
    float phase = fmodf(s, 6);
    int lit = phase < 2 ? 2 : phase < 3 ? 1 : 0; /* green 2 s, amber 1 s, red 3 s */
    panel(3);
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(-0.05f, -1.5f, 0.05f, -1);
    glRectf(-0.42f, -1.08f, 0.42f, 1.18f);
    glColor3f(0.13f, 0.14f, 0.18f);
    for (int i = 0; i < 3; i++) {
        glBegin(GL_POLYGON);
        for (int k = 0; k < 32; k++)
            glVertex2f(0.31f * cosf(k * TAU / 32), 0.77f - 0.72f * i + 0.31f * sinf(k * TAU / 32));
        glEnd();
    }

    /* test: ONE LAMP
     * One list draws the glass of a lamp. It's called for all three, with
     * the map enabled only for the lamp that's lit: the others stay dark. A
     * keeps the surface from when the list was compiled, with the map
     * enabled, so it lights all three. */
    glMapGrid2f(12, 0, 1, 12, 0, 1);
    map_vertices(&disc[0][0][0]);
    glEnable(GL_MAP2_VERTEX_3);
    glNewList(lamp, GL_COMPILE);
    glEvalMesh2(GL_FILL, 0, 12, 0, 12);
    glEndList();
    for (int i = 0; i < 3; i++) {
        if (i == lit)
            glEnable(GL_MAP2_VERTEX_3);
        else
            glDisable(GL_MAP2_VERTEX_3);
        glPushMatrix();
        glTranslatef(0, 0.77f - 0.72f * i, 0);
        glScalef(0.27f, 0.27f, 1);
        glColor3fv(lamps[i]);
        glCallList(lamp);
        glPopMatrix();
    }
    glDisable(GL_MAP2_VERTEX_3);
    /* end test */
    ok[3] = 1;
    for (int i = 0; i < 3; i++) {
        pixel(3, 0, 0.77f - 0.72f * i, px);
        ok[3] &= (px[0] + px[1] > 200) == (i == lit);
    }

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "TRAIN");
    ab_label(PW + 8, PH + 8, "ONE MESH, 3 FLAGS");
    ab_label(8, 8, "COMPILED ONLY");
    ab_label(PW + 8, 8, "ONE LAMP");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("drawn right in each panel: boiler %d, flags %d, sail %d, lamps %d (should be 1 1 1 1)",
              ok[0], ok[1], ok[2], ok[3]);
}
