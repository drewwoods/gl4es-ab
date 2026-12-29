# 29 · Quad strips with a single quad

## The bug

A `GL_QUAD_STRIP` with 4 vertices drew nothing, in a display list or not, with
`glBegin`, `glDrawArrays` or `glDrawElements`.

gl4es first cuts off the vertices at the end that don't complete a primitive.
For quad strips it dropped everything unless there were more than 4, but one
quad takes exactly 4. B lets 4 through: `nb>3` instead of `nb>4`.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **CARDS**: five playing cards from a display list, each a strip of one quad
  with diamonds on it. On A only the diamonds are there.
- **WINDMILL**: `glDrawArrays` with 4 vertices for each sail. On A only the
  spars turn. The tower's strips have two quads each, and are fine.
- **BLINDS**: `glDrawElements` with 4 indices for each slat. On A there are
  none.
- **1 TO 5 QUADS**: strips of 1, 2, 3, 4 and 5 quads. A leaves out only the
  first.

The status line checks a pixel of a single quad in each panel.

## Against native desktop GL

In Chrome, B matches Apple's GL exactly, also at t = 7.3 and 23.6. It differs
from Mesa's by 251 px, along the edges of the last panel's strips. Natively on
Mesa iris's GLES, B is 1 px from Mesa's GL. A differs from both by about
28,500 px.

## The frame time

No clear difference: 0.22 ms on A and 0.23 ms on B in Chrome.
