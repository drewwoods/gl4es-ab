/* 25-parameter-changes: glTexParameter between two draws.
 *
 * gl4es stored filters and wrap modes and passed them on when the texture was
 * bound the next time. A texture that stays bound didn't get them, and a draw
 * that gl4es still had pending got those that came after it. Each panel binds
 * one texture and draws with it several times, with other parameters. Each is
 * plain OpenGL between a "test:" comment and "end test"; build.sh shows those
 * blocks on the page. */
#include <math.h>
#include <stdlib.h>

#include "ab.h"

#define PW 240 /* panel size: four panels in a 2 x 2 grid */
#define PH 180
#define N 16   /* the sprites' size */

static GLuint duck, tile, fish, board;

/* A letter per pixel, top row first. */
static const char *const duck_rows[N] = {
    "................", "......yyyy......", ".....yyyyyy.....", ".....ywkyyy.....", "...oooykyyy.....", "...ooyyyyyy.....",
    ".....yyyyy...y..", "....yyyyyyyyyy..", "...yyyyyyyyyyy..", "...yyyydddyyyy..", "...yyyyyyddyy...", "....yyyyyyyy....",
    "bbbbbyyyyyybbbbb", "bBBbbbbbbbbbBBbb", "bbbbbBBBbbbbbbbb", "bbbbbbbbbbBBbbbb"};
static const char *const fish_rows[N] = {
    "BBBBBBBBBBBBBBBB", "BBBBBBBBBBBBBBBB", "BBBBBBoooBBBBBBB", "BBBBBoorooBBBBBB", "oBBBoorrooooBBBB", "ooBoorrooooooBBB",
    "ooooorroooowkoBB", "ooooorroooowkooB", "oooooorrooooooor", "ooBooorrooooorrB", "oBBBoorroooooBBB", "BBBBBoorooooBBBB",
    "BBBBBBoooBBBBBBB", "BBBBBBBBBBBBBBBB", "BBBBBBBBBBBBBBBB", "BBBBBBBBBBBBBBBB"};

static GLuint texture(int size, const GLubyte *img)
{
    GLuint name;
    glGenTextures(1, &name);
    glBindTexture(GL_TEXTURE_2D, name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, img);
    return name;
}

static GLuint sprite(const char *const rows[N])
{
    static const struct { char c; GLubyte rgb[3]; } palette[] = {
        {'.', {150, 205, 235}}, {'y', {250, 215, 60}}, {'d', {215, 165, 30}}, {'o', {240, 130, 40}}, {'r', {250, 240, 225}},
        {'w', {255, 255, 255}}, {'k', {20, 20, 30}},   {'b', {60, 130, 200}}, {'B', {40, 100, 170}}};
    static GLubyte img[N][N][4];
    for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++)
            for (unsigned p = 0; p < sizeof palette / sizeof palette[0]; p++)
                if (palette[p].c == rows[N - 1 - j][i]) {
                    for (int k = 0; k < 3; k++)
                        img[j][i][k] = palette[p].rgb[k];
                    img[j][i][3] = 255;
                }
    return texture(N, img[0][0]);
}

void demo_init(void)
{
    static GLubyte arrow[32][32][4], check[64][64][4];
    for (int j = 0; j < 32; j++)
        for (int i = 0; i < 32; i++) {
            /* An arrow up and to the right, so that a mirrored copy shows. */
            int stem = abs(i - j) < 3 && i > 5 && i < 24, head = (i > 14 && i < 27 && j > 21 && j < 27) || (j > 14 && j < 27 && i > 21 && i < 27);
            int edge = i < 2 || j < 2 || i > 29 || j > 29;
            const GLubyte c[3] = {edge ? 250 : stem || head ? 250 : 45, edge ? 200 : stem || head ? 245 : 125, edge ? 80 : stem || head ? 230 : 110};
            for (int k = 0; k < 3; k++)
                arrow[j][i][k] = c[k];
            arrow[j][i][3] = 255;
        }
    for (int j = 0; j < 64; j++)
        for (int i = 0; i < 64; i++) {
            int light = ((i / 32) + (j / 32)) & 1;
            for (int k = 0; k < 4; k++)
                check[j][i][k] = k == 3 ? 255 : light ? 235 - 12 * k : 50 + 8 * k;
        }
    duck = sprite(duck_rows);
    fish = sprite(fish_rows);
    tile = texture(32, arrow[0][0]);
    board = texture(64, check[0][0]);
}

/* Panel 0 top left, 1 top right, 2 bottom left, 3 bottom right, in pixels. */
static void panel(int p)
{
    glViewport((p % 2) * PW, (p < 2) * PH, PW, PH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, PW, 0, PH, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* A square with the texture from `from` to `to` in both directions. */
static void square(float x, float y, float size, float from, float to)
{
    glBegin(GL_QUADS);
    glTexCoord2f(from, from), glVertex2f(x, y);
    glTexCoord2f(to, from), glVertex2f(x + size, y);
    glTexCoord2f(to, to), glVertex2f(x + size, y + size);
    glTexCoord2f(from, to), glVertex2f(x, y + size);
    glEnd();
}

/* How many different colors a row of w pixels has: few with hard pixels. */
static int colors(int x, int y, int w)
{
    GLubyte px[PW][4];
    int n = 1;
    glReadPixels(x, y, w, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int i = 1; i < w; i++)
        n += abs(px[i][0] - px[i - 1][0]) + abs(px[i][1] - px[i - 1][1]) + abs(px[i][2] - px[i - 1][2]) > 6;
    return n;
}

void demo_draw(double t)
{
    static const GLfloat corner[2][4][2] = {{{16, 40}, {112, 40}, {112, 136}, {16, 136}}, {{128, 40}, {224, 40}, {224, 136}, {128, 136}}};
    static const GLfloat unit[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    static const GLushort quad[6] = {0, 1, 2, 0, 2, 3};
    float drift = 0.5f + 0.5f * sinf((float)t * 6.2831853f / 10);
    int hard[2], soft[2];

    glViewport(0, 0, AB_W, AB_H);
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);

    /* test: FILTER
     * A duck of 16 x 16 pixels, enlarged 6 times with GL_NEAREST and then GL_LINEAR.
     * On A both are soft: the first was still pending when the filter
     * changed. */
    panel(0);
    glBindTexture(GL_TEXTURE_2D, duck);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    square(16, 40, 96, 0, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    square(128, 40, 96, 0, 1);
    /* end test */
    hard[0] = colors(16, PH + 100, 96), soft[0] = colors(128, PH + 100, 96);

    /* test: WRAP
     * A tile drawn from -0.6 to 1.6 three times: repeated, mirrored, and with
     * its edge stretched. On A all three are stretched. */
    panel(1);
    glBindTexture(GL_TEXTURE_2D, tile);
    for (int i = 0; i < 3; i++) {
        static const GLint wrap[3] = {GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE};
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap[i]);
        square(9 + 76.0f * i, 56, 70, -0.6f, 1.6f);
    }
    /* end test */

    /* test: VERTEX ARRAYS
     * The same as the ducks with glDrawElements, which leaves nothing pending.
     * On A both fish have the filter the texture was bound with. */
    panel(2);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, 0, unit);
    glBindTexture(GL_TEXTURE_2D, fish);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glVertexPointer(2, GL_FLOAT, 0, corner[0]);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, quad);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glVertexPointer(2, GL_FLOAT, 0, corner[1]);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, quad);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    /* end test */
    hard[1] = colors(16, 92, 96), soft[1] = colors(128, 92, 96);

    /* test: MIPMAPS
     * One floor in two halves: GL_NEAREST on the left, which breaks up far
     * away, and GL_LINEAR_MIPMAP_LINEAR on the right, which fades to gray. On A
     * both halves fade. */
    panel(3);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.5f * PW / PH, 0.5f * PW / PH, -0.5f, 0.5f, 1, 200);
    glMatrixMode(GL_MODELVIEW);
    glBindTexture(GL_TEXTURE_2D, board);
    for (int i = 0; i < 2; i++) {
        float left = i ? 0.0f : -120.0f, right = left + 120;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, i ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
        glBegin(GL_QUADS);
        glTexCoord2f(left, drift), glVertex3f(left, -1.2f, -1);
        glTexCoord2f(right, drift), glVertex3f(right, -1.2f, -1);
        glTexCoord2f(right, drift + 119), glVertex3f(right, -1.2f, -120);
        glTexCoord2f(left, drift + 119), glVertex3f(left, -1.2f, -120);
        glEnd();
    }
    /* end test */
    glDisable(GL_TEXTURE_2D);

    glViewport(0, 0, AB_W, AB_H);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, AB_W, 0, AB_H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.85f, 0.85f, 0.90f);
    ab_label(8, PH + 9, "FILTER");
    ab_label(PW + 8, PH + 9, "WRAP");
    ab_label(8, 9, "VERTEX ARRAYS");
    ab_label(PW + 8, PH - 22, "MIPMAPS");
    glColor3f(0.30f, 0.32f, 0.38f);
    glRectf(PW, 0, PW + 1, AB_H);
    glRectf(0, PH, AB_W, PH + 1);
    ab_report("left one hard, right one soft: duck %d %d, fish %d %d (should be 1 1, 1 1)", hard[0] < 16, soft[0] > 24, hard[1] < 16, soft[1] > 24);
}
