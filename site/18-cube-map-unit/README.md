# 18 · Cube maps on the active texture unit

## The bug

gl4es only records `glActiveTexture`, and switches the driver's unit when it
next needs to. It binds 2D textures at the next draw but cube maps at once,
and that bind didn't switch the unit first. After a draw that ended on unit
1, `glActiveTexture(GL_TEXTURE0)` and `glBindTexture(GL_TEXTURE_CUBE_MAP)`
put the cube map on unit 1: unit 0 kept its old one, and unit 1 lost its
own. B switches the unit before the bind.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **PLANET 0, 1, 2**: each planet has its own surface, a cube map on unit 0,
  and its own cloud shadows, a 2D texture on unit 1. B's are green, red and
  blue. On A all three have planet 0's surface, though the clouds change.
- **CITIES**: planet 2 with a second cube map, the lights of its cities,
  added on unit 1. On A both units are wrong: it's planet 0, with planet 2's
  surface added where the lights should be.

The status line says which surface each planet shows, from its middle pixel.

## A second bug the demo avoids

The cube maps have all their smaller levels, though their filter is
`GL_LINEAR`, which doesn't use them. gl4es doesn't always pass a cube map's
filter on to the driver, on A or B: `realize_textures` chooses which of a
unit's textures to set up from what's enabled on the active unit, not on
that one. Planets 0 and 1 are drawn with unit 1 active, so their cube maps
keep the driver's default filter, and without the smaller levels B draws them
black. PR19 fixes it (demo 19).

## Against native desktop GL

Apple's GL and Mesa's agree within 1 level. B differs from Apple by 300 px
in Chrome and from Mesa by 462 px natively on Mesa iris's GLES. Those along
the planets' rims come from the default filter described above. The rest, in
CITIES, are on the edges of the cube's faces, which GLES 3 filters across
and desktop GL 2.1 doesn't. A differs from Apple by 45,872 px.

## The frame time

No clear difference: 2.11 ms on A and 2.18 ms on B in Chrome, 2.0 ms on both
natively on Mesa iris.
