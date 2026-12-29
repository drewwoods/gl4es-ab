# 28 · Quads in display lists

## The bug

In Chrome, a display list with two or more quads in one `glBegin` drew
nothing. Each call raised `GL_INVALID_OPERATION`, "Vertex buffer is not big
enough for the draw call".

gl4es draws quads as triangles with indices. For a list, A put the indices in
a buffer but left the vertices from `glBegin` in client memory. GLES 2 allows
that. Emscripten has to copy such vertices into a buffer of its own first, and
reads the indices to see how many there are. It can't read them from a buffer,
so it copied none.

B keeps the indices in client memory whenever the vertices are there.

A quad on its own was fine: it's drawn as a fan, without indices. So were
quads outside display lists, and natively both sides are right.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **CITY**: every wall, roof and window in a single `glBegin(GL_QUADS)`. On A
  the ground is empty.
- **CRATES**: one list for a crate's sides and bottom, five quads, and one for
  its lid, a single quad. On A only the lids are left.
- **GEARS**: the rings are quad strips, the teeth quads. On A the gears have
  no teeth.
- **POINTS, THEN FILLED**: a ball from `glDrawArrays` in a list. Such lists
  get their vertices in a buffer too, so they worked, unless they were first
  drawn with `glPolygonMode(GL_POINT)`. A draws neither ball.

The status line checks a pixel in each panel.

## Against native desktop GL

In Chrome, B differs from Apple's GL by 5 px and from Mesa's by 17 px, all on
the balls. A differs by about 39,000 px. Natively on Mesa iris's GLES, A and B
are identical, and 1 px from Mesa's GL.

A separate test draws 101 lists and compares each with drawing the same thing
directly: all primitives, from `glBegin`, `glDrawArrays` and
`glDrawElements`. In Chrome B fixes 12 of A's 21 failures. Six more are strips
of a single quad (PR29, demo 29), and three are stippled line loops (TODO.md).

Natively on Linux, A crashes when it exits: gl4es frees lists that have
buffers after its state is gone. B still can, with other lists. PR30 fixes
that.

## The frame time

In Chrome B takes longer because it draws what A leaves out: 0.44 ms against
0.22 ms. Natively, where both draw everything, they take the same: 0.34 ms on
Mesa iris.
