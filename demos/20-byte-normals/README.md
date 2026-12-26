# 20 · Normals in integer types

## The bug

GL maps integer normals to [-1, 1]: 127 as a `GL_BYTE` means 1. gl4es passed
them on as they are, so a unit normal reached the shader 127 long as bytes
and 32767 long as shorts. All that faces the light at all was lit in full.
`GL_NORMALIZE` hid the bug.

B has the driver normalize every type but `GL_FLOAT`, as gl4es already did
for colors.

## What the page shows

One knot four times. Only the type of its normals differs, so all four should
look alike:

- **GL_FLOAT**: the reference, right on both sides.
- **GL_BYTE**, **GL_SHORT**, **GL_INT**: on A flat and overexposed.

The status line gives the largest difference from the float panel. Bytes
are up to 2 levels off on B and on desktop GL: 127 steps are coarse.

## Against native desktop GL

B matches Apple's GL and Mesa's within 1 level, in Chrome and natively on
Mesa iris's GLES. A differs from both by 30,878 px.

## The frame time

No clear difference: 4.28 ms on A and 4.46 ms on B in Chrome, 2.83 and
2.68 ms natively on Mesa iris.
