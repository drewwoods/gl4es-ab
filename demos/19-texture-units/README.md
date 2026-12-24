# 19 · Cube maps and 2D textures on different units

## The bug

Before a draw, gl4es goes through the texture units: it binds each one's 2D
texture, and passes its texture's filter and wrap modes on to the driver.
What a unit holds, a cube map or a 2D texture, depends on what's enabled on
it, but `realize_textures` looked at what's enabled on the *active* unit, for
all of them. With a cube map on one unit and a 2D texture on another, it
missed one of the two:

- With the cube map's unit active, the 2D texture was never bound, so the
  draw used whatever was on that unit before.
- With the 2D texture's unit active, the cube map kept the driver's default
  filter, which needs mipmaps. One without them is black.

Binding a cube map also didn't mark its unit as changed, so of several
bound in turn on one unit, only the first got its filter.

B looks at each unit's own enables and marks the unit on every bind. It now
gets to cube maps it used to skip, so it also leaves them out of a step
that generates mipmaps for a 2D texture.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **CUBE MAPS ON 0**: two moons and a planet, each with a cube map, one
  after the other on unit 0. On A the planet is black.
- **CUBE MAP 0, 2D 1**: the Earth, a cube map, and its clouds, a 2D texture.
  On A it wears the red bauble's gold zigzag instead of the clouds.
- **2D 0, CUBE MAP 1**: a green bauble that reflects the sky, a cube map. On
  A it isn't green: the sky is reflected in the stars from the panels above.
- **2D 0, 2D 1, CUBE 2**: a red bauble with a gold zigzag, and the sky on
  unit 2. On A it reflects nothing.

The status line checks each panel's pixels for the texture A misses.

Both sides still have the bug PR18 fixes (demo 18), which binds cube maps to
the wrong unit. The demo loads and draws its textures in an order that avoids
it: adding PR18 to A or to B doesn't change a pixel.

## Against native desktop GL

B matches Apple's GL and Mesa's to the eye, in Chrome and natively on Mesa
iris's GLES: no channel is more than 14 levels off, and no pixel counts as
different. A differs from Apple by 50,441 px.

## The frame time

No clear difference: about 3.2 ms on both in Chrome, and 3.8 ms on both
natively on Mesa iris.
