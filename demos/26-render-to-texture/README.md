# 26 · Drawing into textures

## The bug

gl4es can ask the driver at the start what it's able to do. Without that
hardware test (`LIBGL_NOTEST`, or a host that passes no function to look up GL
functions, as on this page and in gl-repl) it assumes defaults. It had none for
the number of color attachments, which stayed 0. `glFramebufferTexture2D` then
refused even `GL_COLOR_ATTACHMENT0`, with `GL_INVALID_ENUM`.

So nothing could be drawn into a texture. `glGetTexImage` failed too, as it
attaches the texture to a framebuffer object to read it.

B defaults to 1, which every driver with framebuffer objects has.

## What the page shows

- **PICTURE**: a turning cube, drawn into a texture that a box wears on all
  sides. On A the box is black.
- **WATER**: a boat and its reflection, which is drawn into a texture first. On
  A the water is black.
- **GLOW**: a neon sign, blurred in two steps through two textures. On A it
  doesn't glow.
- **READ BACK**: the boat, 32 x 32 texels, read with `glGetTexImage` and drawn as
  dots. On A all are black.

The status line checks a pixel in each of the first three, and counts the texels
that aren't black in the last.

## Against native desktop GL

B matches Apple's GL and Mesa's within 2 levels, in Chrome and natively on
Mesa iris's GLES. A differs from both by 58,135 px.

## The frame time

B takes longer because it draws the textures, which A doesn't: 4.8 to 5.3 ms
against 4.7 to 4.9 ms in Chrome, 3.11 against 2.00 ms natively on Mesa iris.
Mesa's desktop GL takes 3.62 ms.
