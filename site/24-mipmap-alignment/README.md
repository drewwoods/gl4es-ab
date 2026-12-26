# 24 · Small mipmap levels

## The bug

For `GL_GENERATE_MIPMAP`, gl4es makes the smaller levels itself, without
padding between their rows. But it uploaded them with the program's
`GL_UNPACK_ALIGNMENT`, 4 by default: the driver then expects every row to start
at a multiple of 4 bytes. The 2x2 level of a luminance texture has rows of 2
bytes, so the second was read from behind the buffer. That's garbage in the
picture, and memory that isn't gl4es's to read.

It hits every level whose rows aren't a multiple of 4 bytes: the last ones of
luminance, alpha and RGB textures. RGBA is safe.

B uploads the levels with an alignment of 1 and then restores the program's.

## What the page shows

- **LUMINANCE**: a meadow. On A it has dark stripes in the distance.
- **RGB**: a mosaic. On A it turns green and yellow far away.
- **NARROW**: barber's poles, 4 texels wide and 256 high. From the second level
  on, no row is a multiple of 4 bytes. On A only the nearest poles are right.
- **ALPHA**: a net. On A it has stripes in the distance.

A shows what happens to be in memory, so its stripes change from run to run.

The status line gives the difference between the far rows, and the least red
on a pole.

## Against native desktop GL

B matches Apple's GL in Chrome within 4 levels, and Mesa's natively on Mesa
iris's GLES within 2. The two differ from each other by 1,118 px, along
the horizon and the poles. A differs from Apple by about 17,000 px.

`./crashtest.sh 24-mipmap-alignment` passes: AddressSanitizer reports a heap
buffer overflow on A, and nothing on B.

## The frame time

No clear difference: 2.82 and 2.83 ms in Chrome, 2.8 to 3.4 ms on both natively
on Mesa iris, which switches between the two from run to run.
