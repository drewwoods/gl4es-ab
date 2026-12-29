# 11 · The deferred accumulation buffer

PR11 keeps a batch that starts with `GL_LOAD` as snapshots, summed in one
shader pass at `GL_RETURN`, instead of blending every pass into the
half-float buffer. A is PR10's tip. The scene is demo 10's.

In Chrome on an M2, B and A both differ from Apple's GL by 0, 1, 0 and
813 px per panel. B differs from A only in the two panels that start with
`GL_LOAD` (JITTER AA 8,366 px, SOFT SHADOW 20,090 px), by at most 1 level of
255. MOTION BLUR and TRAIL start with a clear, take the old path, and are
identical.

The page measures no clear difference (0.60 ms on A, 0.59 ms on B): it times
the CPU. Waiting for the GPU as well, 16 passes over the whole window take 2.2
ms in Chrome on an M2, against 2.7 ms on A.
