# 25 · Texture parameters between two draws

## The bug

gl4es stored filters and wrap modes and passed them on when the texture was
bound the next time. A program that binds a texture once and then changes its
parameters between draws ran into two faults:

- `glDrawElements` and `glDrawArrays` used the old parameters: the texture
  stayed bound, so they weren't passed on.
- `glBegin`/`glEnd` draws can wait in gl4es for more of the same. One still
  waiting then got the parameters meant for the next.

B draws what's waiting before it changes a parameter, and passes the change on
at the next draw.

PR14 contains the same change, as a part of its 3D textures. The two conflict
in those lines.

## What the page shows

Each panel binds one texture and draws with it several times:

- **FILTER**: a duck with `GL_NEAREST`, then with `GL_LINEAR`. On A both are
  soft.
- **WRAP**: a tile repeated, mirrored, and with its edge stretched. On A all
  three are stretched.
- **VERTEX ARRAYS**: a fish like the duck, but with `glDrawElements`. On A both
  are hard.
- **MIPMAPS**: a floor, the left half without mipmaps, the right with. On A both
  halves have them.

The status line counts the colors in a row of each picture: few in a hard one,
many in a soft one.

## Against native desktop GL

B matches Apple's GL and Mesa's within 2 levels, in Chrome and natively on Mesa
iris's GLES. A differs from both by 16,577 px.

## The frame time

No clear difference: 1.93 and 1.98 ms in Chrome, 1.80 and 1.84 ms natively on
Mesa iris.
