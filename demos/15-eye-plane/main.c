/* Translate a square and its S plane together. */
#include <math.h>
#include "ab.h"

void demo_init(void)
{
    /* Center the stripe at S = 0 by adding 0.5 after texgen. */
    const GLubyte stripe[] = {
        255, 255, 255, 255, 255, 255, 135, 55, 55, 135, 255, 255, 255, 255, 255, 255
    };
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, 16, 1, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, stripe);
    glMatrixMode(GL_TEXTURE);
    glTranslatef(.5f, 0, 0);
    glMatrixMode(GL_MODELVIEW);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glClearColor(1, 1, 1, 1);
}

void demo_draw(double t)
{
    GLfloat x = .5f * sinf(1.57079633f * (float)t);
    GLfloat plane[4];
    glClear(GL_COLOR_BUFFER_BIT);

    /* test: GL_EYE_PLANE
     * The shadow should follow the orange square. Freeze at 1 s.
     * With x = 0.5 the stored plane should be (1, 0, 0, -0.5).
     * On A the last coefficient stays zero and the shadow stays centered. */
    glPushMatrix();
    glTranslatef(x, 0, 0);
    glTexGenfv(GL_S, GL_EYE_PLANE, (GLfloat[]){1, 0, 0, 0});
    glColor3ub(232, 93, 30);
    glRectf(-.2f, -.15f, .2f, .38f);
    glPopMatrix();

    glGetTexGenfv(GL_S, GL_EYE_PLANE, plane);
    glColor3f(1, 1, 1);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_2D);
    glRectf(-1, -.32f, 1, -.22f);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    /* end test */

    ab_report("S plane offset = %.3f (expected %.3f)", plane[3], -x);
}
