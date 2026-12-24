/* 14-texture-3d: 3D textures, and q from eye-linear texture generation.
 *
 * Three panels sample a GL_TEXTURE_3D: with generated coordinates, with
 * explicit ones under a texture matrix, and projected. One projects a 2D
 * texture. A has no 3D textures (it keeps one slice, as a 2D texture), and
 * drops a generated q, which a projection divides by. Each panel is plain
 * OpenGL between a "test:" comment and "end test"; build.sh shows those
 * blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 32   /* 3D texture size */
#define FRAMES 16

static GLuint wood, smoke, cookie, film;
static GLint depth;

static GLubyte byte(float v)
{
    return (GLubyte)(255 * (v < 0 ? 0 : v > 1 ? 1 : v) + 0.5f);
}

/* A new texture with linear filtering, clamped at its edges. */
static GLuint texture(GLenum target)
{
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(target, name);
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (target == GL_TEXTURE_3D)
        glTexParameteri(target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return name;
}

void demo_init(void)
{
    GLubyte *vol = malloc(4 * 2 * N * 2 * N * 2 * N), *p = vol;

    /* Wood: growth rings around an axis near one edge of the block, running
     * along r, so the slices differ only by a slow wobble. */
    for (int k = 0; k < 2 * N; k++)
        for (int j = 0; j < 2 * N; j++)
            for (int i = 0; i < 2 * N; i++) {
                float x = (i + 0.5f) / (2 * N), y = (j + 0.5f) / (2 * N), z = (k + 0.5f) / (2 * N);
                float dx = x - 0.3f - 0.10f * sinf(4 * z), dy = y - 0.35f - 0.08f * cosf(5 * z);
                float ring = 0.5f + 0.5f * cosf(6.2831853f * 7 * sqrtf(dx * dx + dy * dy));
                *p++ = byte(0.50f + 0.40f * ring);
                *p++ = byte(0.26f + 0.36f * ring);
                *p++ = byte(0.10f + 0.24f * ring);
                *p++ = 255;
            }
    wood = texture(GL_TEXTURE_3D);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA, 2 * N, 2 * N, 2 * N, 0, GL_RGBA, GL_UNSIGNED_BYTE, vol);
    glGetTexLevelParameteriv(GL_TEXTURE_3D, 0, GL_TEXTURE_DEPTH, &depth);

    /* Smoke: a soft ring around r, its color changing along it, with
     * premultiplied alpha. Clear at every face of the volume. */
    p = vol;
    for (int k = 0; k < N; k++)
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                float x = (2 * i + 1.0f) / N - 1, y = (2 * j + 1.0f) / N - 1, z = (2 * k + 1.0f) / N - 1;
                float d = sqrtf(x * x + y * y) - 0.62f, a = atan2f(y, x);
                float density = 0.45f * expf(-(d * d + z * z) / 0.025f) - 0.01f;
                *p++ = byte(density * (0.6f + 0.4f * cosf(a)));
                *p++ = byte(density * (0.6f + 0.4f * cosf(a - 2.0944f)));
                *p++ = byte(density * (0.6f + 0.4f * cosf(a + 2.0944f)));
                *p++ = byte(density);
            }
    smoke = texture(GL_TEXTURE_3D);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA, N, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, vol);

    /* What the spotlight projects: a window with a cross in it, dim outside. */
    p = vol;
    for (int j = 0; j < 2 * N; j++)
        for (int i = 0; i < 2 * N; i++) {
            float x = fabsf((i + 0.5f) / N - 1), y = fabsf((j + 0.5f) / N - 1);
            float bar = x < y ? x : y, r = sqrtf(x * x + y * y);
            /* 0 to 1 within a texel of the edges */
            float disc = (0.9f - r) * N + 0.5f, gap = fmaxf(bar - 0.06f, 0.25f - r) * N + 0.5f;
            float lit = fminf(fminf(disc, gap), 1);
            lit = lit < 0 ? 0 : lit;
            *p++ = byte(0.22f + 0.78f * lit);
            *p++ = byte(0.24f + 0.72f * lit);
            *p++ = byte(0.32f + 0.48f * lit);
            *p++ = 255;
        }
    cookie = texture(GL_TEXTURE_2D);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2 * N, 2 * N, 0, GL_RGBA, GL_UNSIGNED_BYTE, vol);

    /* Film: one frame per slice, a clock hand going round, each frame's
     * background its own color. Loaded a slice at a time. */
    film = texture(GL_TEXTURE_3D);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA, N, N, FRAMES, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    for (int k = 0; k < FRAMES; k++) {
        float hue = 6.2831853f * k / FRAMES, hx = sinf(hue), hy = cosf(hue);
        p = vol;
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                float x = (2 * i + 1.0f) / N - 1, y = (2 * j + 1.0f) / N - 1;
                float along = x * hx + y * hy, across = fabsf(x * hy - y * hx);
                int edge = i == 0 || j == 0 || i == N - 1 || j == N - 1;
                int hand = across < 0.1f && along > -0.1f && along < 0.75f;
                *p++ = edge ? 50 : hand ? 255 : byte(0.45f + 0.35f * cosf(hue));
                *p++ = edge ? 52 : hand ? 255 : byte(0.45f + 0.35f * cosf(hue - 2.0944f));
                *p++ = edge ? 64 : hand ? 255 : byte(0.45f + 0.35f * cosf(hue + 2.0944f));
                *p++ = 255;
            }
        glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, k, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, vol);
    }
    free(vol);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right: its
 * viewport, and a camera looking down at the origin from distance d. The
 * camera is in the projection matrix and the modelview matrix starts as the
 * identity, so eye space, where GL_EYE_LINEAR works, is the scene's own
 * space and the eye planes below are used as given. */
static void panel(int p, float d, float pitch)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.36f * PW / PH, 0.36f * PW / PH, -0.36f, 0.36f, 1, 30);
    glTranslatef(0, 0, -d);
    glRotatef(pitch, 1, 0, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* A box from (x0, y0, z0) to (x1, y1, z1), each side shaded by a constant. */
static void box(float x0, float y0, float z0, float x1, float y1, float z1)
{
    static const GLfloat shade[6] = {0.80f, 0.70f, 1.00f, 0.50f, 0.92f, 0.60f};
    static const unsigned char v[6][4] = { /* corners: bit 0 is x, 1 is y, 2 is z */
        {1, 3, 7, 5}, {4, 6, 2, 0}, {2, 6, 7, 3}, {0, 1, 5, 4}, {4, 5, 7, 6}, {1, 0, 2, 3}};
    glBegin(GL_QUADS);
    for (int f = 0; f < 6; f++) {
        glColor3f(shade[f], shade[f], shade[f]);
        for (int k = 0; k < 4; k++)
            glVertex3f(v[f][k] & 1 ? x1 : x0, v[f][k] & 2 ? y1 : y0, v[f][k] & 4 ? z1 : z0);
    }
    glEnd();
}

/* A floor and three blocks around its middle, which stays clear. */
static void stage(void)
{
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glVertex3f(-6, 0, 6);
    glVertex3f(6, 0, 6);
    glVertex3f(6, 0, -6);
    glVertex3f(-6, 0, -6);
    glEnd();
    box(-1.7f, 0, -0.5f, -1.0f, 0.9f, 0.2f);
    box(0.9f, 0, -1.3f, 1.6f, 1.4f, -0.6f);
    box(0.7f, 0, 0.7f, 1.2f, 0.5f, 1.2f);
}

/* Eye planes that project a texture from the point l onto the origin, like
 * a slide projector: q is the distance along the beam, and s / q and t / q
 * run from 0 to 1 across it. slope is the tangent of the beam's half angle. */
static void projector(const GLfloat l[3], float slope, GLfloat s[4], GLfloat t[4], GLfloat q[4])
{
    float len = sqrtf(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]), flat = sqrtf(l[0] * l[0] + l[2] * l[2]);
    float f[3] = {-l[0] / len, -l[1] / len, -l[2] / len};          /* along the beam */
    float r[3] = {l[2] / flat, 0, -l[0] / flat};                   /* to its right */
    float u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
    s[3] = t[3] = q[3] = 0;
    for (int i = 0; i < 3; i++) {
        q[i] = f[i];
        s[i] = 0.5f * f[i] + 0.5f / slope * r[i];
        t[i] = 0.5f * f[i] - 0.5f / slope * u[i];
        s[3] -= s[i] * l[i];
        t[3] -= t[i] * l[i];
        q[3] -= q[i] * l[i];
    }
}

void demo_draw(double t)
{
    float turn = (float)fmod(t * 36, 360), a = (float)t * 6.2831853f / 10;
    GLfloat light[3] = {2.4f * cosf(a), 3.4f, 2.4f * sinf(a)};
    GLfloat s[4], tt[4], r[4], q[4];
    GLubyte spot[4] = {0}, frame[4] = {0};
    int k = (int)(t * 4) % FRAMES;

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* test: SOLID WOOD
     * A block cut from a 3D texture of growth rings: S, T and R are generated
     * from the block's own coordinates, so the rings on its ends meet the
     * grain on its sides and wander along the block. A has one slice for the
     * whole length: the same rings on both ends, and straight stripes
     * between them. */
    panel(0, 5.6f, 28);
    glTranslatef(0, 0.15f, 0);
    glRotatef(turn, 0, 1, 0);
    glBindTexture(GL_TEXTURE_3D, wood);
    glEnable(GL_TEXTURE_3D);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGenfv(GL_S, GL_OBJECT_PLANE, (GLfloat[]){0.5f, 0, 0, 0.5f});
    glTexGenfv(GL_T, GL_OBJECT_PLANE, (GLfloat[]){0, 0.5f, 0, 0.5f});
    glTexGenfv(GL_R, GL_OBJECT_PLANE, (GLfloat[]){0, 0, 0.5f, 0.5f});
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glEnable(GL_TEXTURE_GEN_R);
    box(-1, -0.7f, -1, 1, 0.7f, 1);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_GEN_R);
    glDisable(GL_TEXTURE_3D);
    /* end test */

    /* test: SMOKE RING
     * A volume drawn as 48 blended slices facing the viewer, back to front.
     * The slices stay put and the texture matrix turns the volume inside
     * them: a ring of smoke, tumbling. A only has the volume's first slice,
     * which is empty. */
    panel(1, 4, 0);
    glBindTexture(GL_TEXTURE_3D, smoke);
    glEnable(GL_TEXTURE_3D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glMatrixMode(GL_TEXTURE);
    glTranslatef(0.5f, 0.5f, 0.5f);
    glRotatef(turn, 0.3f, 1, 0.2f);
    glTranslatef(-0.5f, -0.5f, -0.5f);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    for (int i = 0; i < 48; i++) {
        float z = (i + 0.5f) / 48;
        glTexCoord3f(0, 0, z); glVertex3f(-1, -1, 2 * z - 1);
        glTexCoord3f(1, 0, z); glVertex3f(1, -1, 2 * z - 1);
        glTexCoord3f(1, 1, z); glVertex3f(1, 1, 2 * z - 1);
        glTexCoord3f(0, 1, z); glVertex3f(-1, 1, 2 * z - 1);
    }
    glEnd();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_3D);
    /* end test */

    /* test: SPOTLIGHT (2D, Q)
     * A 2D texture projected from a light circling above, always aimed at
     * the middle: S, T and Q are eye linear, and each pixel's texture
     * coordinates are s / q and t / q. The light's window lies across the
     * floor and the blocks. Without q nothing is divided, and most of the
     * floor falls outside the texture. */
    panel(2, 6, 40);
    projector(light, 0.45f, s, tt, q);
    glBindTexture(GL_TEXTURE_2D, cookie);
    glEnable(GL_TEXTURE_2D);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, s);
    glTexGenfv(GL_T, GL_EYE_PLANE, tt);
    glTexGenfv(GL_Q, GL_EYE_PLANE, q);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glEnable(GL_TEXTURE_GEN_Q);
    stage();
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_GEN_Q);
    glDisable(GL_TEXTURE_2D);
    /* end test */
    glReadPixels(PW / 2, PH / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, spot);

    /* test: FILM (3D, Q)
     * The same projector showing a film: a 3D texture with a frame in each
     * slice, 4 a second. r / q picks the frame, so the R plane is the Q
     * plane times the frame's depth. A has only the frame loaded last, and
     * doesn't divide by q. */
    panel(3, 6, 40);
    projector((GLfloat[]){0.8f, 3.4f, 2.6f}, 0.45f, s, tt, q);
    for (int i = 0; i < 4; i++)
        r[i] = (k + 0.5f) / FRAMES * q[i];
    glBindTexture(GL_TEXTURE_3D, film);
    glEnable(GL_TEXTURE_3D);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGenfv(GL_S, GL_EYE_PLANE, s);
    glTexGenfv(GL_T, GL_EYE_PLANE, tt);
    glTexGenfv(GL_R, GL_EYE_PLANE, r);
    glTexGenfv(GL_Q, GL_EYE_PLANE, q);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glEnable(GL_TEXTURE_GEN_R);
    glEnable(GL_TEXTURE_GEN_Q);
    stage();
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_GEN_R);
    glDisable(GL_TEXTURE_GEN_Q);
    glDisable(GL_TEXTURE_3D);
    /* end test */
    glReadPixels(PW + PW / 2, PH / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, frame);

    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.75f, 0.75f, 0.80f);
    ab_label(8, PH + 8, "SOLID WOOD");
    ab_label(PW + 8, PH + 8, "SMOKE RING");
    ab_label(8, 8, "SPOTLIGHT (2D, Q)");
    ab_label(PW + 8, 8, "FILM (3D, Q)");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("GL_TEXTURE_DEPTH %d (should be %d); middle of the spotlight: %d (should be 255); "
              "of the film: %d (should be 255)", depth, 2 * N, spot[0], frame[0]);
}
