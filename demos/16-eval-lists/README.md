# 16 · Evaluated surfaces in display lists

## The bug

`glEvalMesh2` in a display list has to be evaluated when the list is called,
with the maps, grid and enables of that moment. gl4es walked the grid while
the list was compiled, but only recorded `glEnable` and `glDisable`. So:

- A list that enables its own map lost its surfaces: while it was compiled,
  the map wasn't enabled yet.
- A map enabled only while compiling was drawn on every call, even with the
  map disabled.

`glMap2` and `glMapGrid2` weren't recorded either. They changed the current
map and grid while compiling, and calling the list didn't set them.

B records all three, in order, and runs them when the list is called.

## What the page shows

Each panel's OpenGL is listed on the page under the frames:

- **TRAIN**: a steam engine and its wheels in display lists. A draws only
  the parts made of quads: the frame, cab and spokes.
- **ONE MESH, 3 FLAGS**: a list with a single `glEvalMesh2`, called once per
  flag with that flag's map. On A there are just poles.
- **COMPILED ONLY**: a list that defines the boat's pennant is compiled while
  the sail is the current map, and called later. On A the pennant replaces
  the sail.
- **ONE LAMP**: one list for all three lamps of a signal, with the map
  enabled only for the one that's lit. A lights all three.

The status line checks a pixel in each panel, and all three lamps.

The normals of the train are a map of their own, not `GL_AUTO_NORMAL`, which
is wrong on both sides without PR17 (demo 17).

Both sides have another bug in Chrome: quads that share a `glBegin` in a
display list disappear (PR28, demo 28). The train's boxes have a `glBegin` for
each face, which avoids it.

## Against native desktop GL

B matches Apple's GL and Mesa's in Chrome and natively on Mesa iris's GLES:
no channel is more than 4 levels off, and no pixel counts as different. A
differs from both by 20,692 px.

gl4es's `tests/eval-list.c` has 36 checks of evaluators in lists, among them
nested lists, `GL_COMPILE_AND_EXECUTE`, and the current color and normal
after a mesh. A fails 18 and B none, in Chrome and natively.

## The frame time

B takes longer because it draws the surfaces A leaves out: 5.5 ms against
2.6 ms in Chrome, and 3.1 ms against 2.6 ms natively on Mesa iris.

A list is now evaluated on every call, which costs the same as drawing the
surfaces directly. With a list that A does draw, 64 patches compiled with
their maps already enabled, B takes about half as long in Chrome: 2.2 ms
against 4.5 ms. A draws each strip of the mesh on its own.
