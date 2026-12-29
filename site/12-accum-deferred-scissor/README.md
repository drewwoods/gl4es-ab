# 12 · Accumulation snapshots of the scissor box

PR12 makes PR11's snapshots cheaper. `glAccum` only affects the scissor box,
but PR11 copies the whole window for every pass. PR12 copies just the box, to
its own place in the snapshot. A is PR11's tip. The scene is demo 10's, where
each panel is a quarter of the window with its own scissor box.

A and B are identical to the pixel, in Chrome and natively on Mesa iris. Both
differ from Apple's GL by 0, 1, 0 and 813 px per panel, like demo 11: the last
is TRAIL, which needs `GL_MULT` (demo 13).

## The frame time

The page measures no clear difference (0.59 ms on both): it times the CPU, and
this window is small. The copying is the GPU's work and grows with the window.
A separate test in Chrome on an M2 waits for the GPU: 16 passes in a
1920x1200 window, in ms per frame, two runs each.

| Scissor box | A | B |
|---|---|---|
| the whole window | 9.5, 10.3 | 9.4, 10.8 |
| half of it | 8.4, 9.1 | 5.3, 5.9 |
| a quarter | 7.1, 7.8 | 2.8, 2.9 |

Natively on Mesa iris it shows in this demo too: 2.5 ms, against 3.2 to 3.4 ms
on A.
