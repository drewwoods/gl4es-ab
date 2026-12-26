# 22 · Limits on the mipmap level

## The bug

`GL_TEXTURE_MIN_LOD` and `GL_TEXTURE_MAX_LOD` limit which mipmap levels a
texture is drawn with. gl4es stored both, and `glGetTexParameter` returned
them, but they never reached the driver.

B passes them on where the driver is GLES 3.0 or WebGL 2. GLES 2.0 has no
such limits, so there nothing changes.

## What the page shows

- **LEVELS 0 TO 5**: one picture, limited to one level at a time, from 128
  texels across down to 4. On A all six are sharp.
- **MIN LOD, FOCUS**: a camera's focus moves along a row of cards. The minimum
  blurs those out of focus. On A all stay sharp.
- **MAX LOD, ATLAS**: grass, road and wall share one texture. Its smallest
  levels mix them with an unused pink; the maximum keeps those out. On A the
  road ends in pink.
- **RELIEF ON, OFF**: a normal-mapped wall. The minimum reduces the right half's
  map to its mean. On A it keeps its relief.

The status line shows whether the limits can be read back (always 1) and
whether they have an effect.

Every setting has its own texture object. With one object and changes between
the draws, both sides fail: that's PR25's bug (demo 25).

## Against native desktop GL

B matches Apple's GL in Chrome within 4 levels, and Mesa's natively on Mesa
iris's GLES within 2. The two differ from each other by 86 px, along the edges
of the texels in LEVELS. A differs from Apple by 24,051 px.

## The frame time

No clear difference: 2.75 ms on both in Chrome, 2.2 ms on both natively on
Mesa iris.
