# 17 · Normals from GL_AUTO_NORMAL

## The bug

With `GL_AUTO_NORMAL` enabled, an evaluated surface gets its normals from
the cross product of its two tangents. gl4es's `cross3` used the fourth
components, `a[3]` and `b[3]`, in the y of that product, where it needs the
third, `a[2]` and `b[2]`.

A `GL_MAP2_VERTEX_3` surface has no fourth component, so y came from memory
that was never written. That is often 0, which turns every normal sideways
and shades a sphere like a cone. A `GL_MAP2_VERTEX_4` surface does have one,
w, so there y was wrong in a repeatable way. B changes the two indices.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **VASE**: 16 cubic `GL_MAP2_VERTEX_3` patches lit from above. A shades it
  like a cylinder.
- **RATIONAL TORUS**: 16 `GL_MAP2_VERTEX_4` patches with weights, turning
  under the same light. A has dark bands and creases that turn with it.
- **WAVES**: one patch with moving control points, lit from straight above.
  Only y catches the light, so A shows just the ambient light.
- **X, Y, Z AS R, G, B**: a torus lit red along x, green along y and blue
  along z, so its colors are its normals. On A green is missing or wrong.

The status line reads the square in the middle of the last panel, whose
normal is (0, 0.6, 0.8): 0 153 204 on B. On A it depends on what was left in
memory. In Chrome it reads 0 0 188, left there by the rational torus drawn
earlier (without that panel, 0 0 255: y is 0). Natively it's 0 0 255.

The surfaces are drawn directly, not from display lists, where
`glEvalMesh2` has a bug of its own (PR16).

## Against native desktop GL

B matches Mesa's desktop GL within 1 level everywhere, in Chrome and
natively on Mesa iris's GLES. A differs from it by 47,758 px natively.

B matches Apple's GL to the pixel too, except in RATIONAL TORUS (6,529 px):
Apple draws creases along the seams between the patches, where the torus is
smooth. Mesa and B don't.

## The frame time

In Chrome there's no difference: 2.20 ms and 2.19 ms. Natively on Mesa iris
B takes 2.4 ms and A 5.2 ms. What A finds in memory there is a denormal
number, which the CPU (an Intel N95) computes with very slowly: 8.4 million
floating-point assists over 300 frames, against none for B.
