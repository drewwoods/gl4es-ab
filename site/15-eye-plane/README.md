# 15 · Projected shadow with GL_EYE_PLANE

**Freeze at 1 second.** The orange square has moved half a unit to the
right. On A its shadow stays centered. On B it follows the square, as on
desktop OpenGL. At 0 seconds both sides agree.

The demo sets the S plane to `(1, 0, 0, 0)` under a modelview translation
of +0.5 along X. After popping the matrix it draws a fixed rectangle with
`GL_EYE_LINEAR` texture generation. The saved plane alone places the stripe.

The status line reads the last coefficient with `glGetTexGenfv`. It should
be −0.5 so that S = x − 0.5. A returns 0. B transforms the plane as a row
vector times the inverse modelview, preserving the translation.
