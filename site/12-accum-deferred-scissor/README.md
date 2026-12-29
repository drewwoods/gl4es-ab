# 12 · Accumulation snapshots of the scissor box

PR12 makes PR11's snapshots smaller. `glAccum` only affects the scissor box,
but PR11 copies the whole window for every pass. PR12 copies just the box. A is
PR11's tip. The scene is demo 10's, where each panel is a quarter of the
window with its own scissor box.

A and B are identical to the pixel, in Chrome and natively on Mesa iris. Both
differ from Apple's GL by 0, 1, 0 and 813 px per panel, like demo 11: the last
is TRAIL, which needs `GL_MULT` (demo 13). Only the two panels that start with
`GL_LOAD` (JITTER AA, SOFT SHADOW) use snapshots.

The page measures no clear difference (0.59 ms on A, 0.60 ms on B): it times
the CPU, and the copying is the GPU's work. Waiting for the GPU as well, 16
passes over a quarter of the window took 2.0 ms in Chrome on an M2, against
2.1 ms on A, which is within the noise. gl-repl measured 4% when the patch was
written.

All panels here have the same size. With scissor boxes of different sizes in
one frame, B is slower: it makes new textures each time the size changes. Two
such boxes with 8 passes each took 4.5 to 4.7 ms in Chrome, against
2.2 ms on A.
