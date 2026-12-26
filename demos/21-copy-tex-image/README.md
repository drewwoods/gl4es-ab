# 21 · Textures from the framebuffer

## The bug

`glCopyTexImage2D` creates a texture from what's on the screen. gl4es copied
on the GPU, straight in the driver, but didn't write down that the texture
now has an image. If that was its first, gl4es went on taking it for empty
and drew without it: white.

`glCopyTexSubImage2D` worked, but copied on the GPU only into RGBA textures.
For RGB it read the pixels back and uploaded them again, which stalls. For
`GL_LUMINANCE` it also got the color wrong: GL takes red, the conversion on
the CPU mixed red, green and blue.

B creates the image with `glTexImage2D`, which does the bookkeeping, and
fills it with `glCopyTexSubImage2D`, which now copies RGB and luminance on the
GPU too, and renews `GL_GENERATE_MIPMAP` levels afterwards.

## What the page shows

Each panel first draws a turning cube, copies it into a texture, paints over
it and then uses the texture:

- **NEW TEXTURE, RGB**: a television shows the cube. White on A.
- **LUMINANCE**: an old one, in the cube's red channel. White on A.
- **WITH MIPMAPS**: a floor of them, with `GL_GENERATE_MIPMAP`. White on A.
- **SUB IMAGE, RGB**: a box. Its texture had an empty image from the start, so
  A gets it right, the slow way.

The status line checks that each picture isn't white.

## Against native desktop GL

B matches Apple's GL and Mesa's within 4 levels, in Chrome and natively on
Mesa iris's GLES. A differs from both by 41,952 px.

## The frame time

B is faster, though it draws more: 0.38 ms against 3.74 ms in Chrome, 0.30
against 0.89 ms natively on Mesa iris. A's time goes to reading back the
box's picture.
