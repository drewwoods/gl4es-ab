# 14 · 3D textures and projective texture coordinates

## The bug

gl4es had no 3D textures: `glTexImage3D` loaded the first slice as a 2D
texture, `glTexSubImage3D` overwrote that slice, and the r coordinate was
ignored. Separately, a q coordinate made with `glTexGen` was dropped unless
a texture matrix was set, so projected textures weren't divided by it.

| Commit | |
|---|---|
| Implement hardware GL_TEXTURE_3D support | `GL_TEXTURE_3D` is a real 3D texture where the driver has them (GLES 3, WebGL 2 or `GL_OES_texture_3D`), and still one 2D slice where it doesn't |
| Generate q for eye-linear texgen on 2D textures | generated coordinates always have all four components, so q reaches the projective lookup, for 2D and 3D textures |
| Keep a program's own mipmap levels for cube maps and 3D textures | gl4es no longer replaces them with generated ones at the first draw |

The second commit is needed for both of the bottom panels: with only the
first, they look the same as on A.

The third isn't visible here, since nothing in the demo has mipmaps. It
fixes a mistake in the first, which made gl4es replace the levels a program
had loaded for a cube map, and gives 3D textures the same treatment.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **SOLID WOOD**: a block cut from a 64³ texture of growth rings, with S, T
  and R generated from its own coordinates. On B the rings wander along the
  block; on A one slice serves for its whole length, so its sides have
  straight stripes.
- **SMOKE RING**: a 32³ volume drawn as 48 blended slices, turned by the
  texture matrix. A has only the volume's first slice, which is empty.
- **SPOTLIGHT (2D, Q)**: a 2D texture projected from a circling light, with
  eye-linear S, T and Q. On B the window of light lies across the floor and
  the blocks; on A nothing is divided by q and only scraps of it are left.
- **FILM (3D, Q)**: the same with a 3D texture whose 16 slices are the
  frames of a film, loaded one at a time with `glTexSubImage3D`. r / q
  picks the frame. A has only the last frame, undivided.

The status line reads the wood's `GL_TEXTURE_DEPTH` and the middle pixel of
the two projections, with the values desktop GL gives.

The camera is in the projection matrix and the eye planes are set under an
identity modelview matrix, so the wrong eye planes PR15 fixes (demo 15)
don't come into it.

## Against native desktop GL

B matches Apple's GL and Mesa's to the eye: in Chrome no channel is more
than 1 level from Apple, or 7 from Mesa, and natively on Mesa iris's GLES
none is more than 1 from Mesa. A differs from Apple by 51,814 px.

Not shown: `GL_OES_texture_3D` on a GLES 2 driver, mipmapped 3D textures,
`glCopyTexSubImage3D`, and 3D textures in display lists, which aren't
implemented.

## The frame time

No clear difference: about 1.3 ms on both in Chrome, and 3.4 ms on A and
3.6 ms on B natively on Mesa iris. The two don't draw the same thing, so this
doesn't compare them at the same work.
