# 23 · Mipmaps that keep their color

## The bug

For `GL_GENERATE_MIPMAP`, gl4es makes the smaller levels itself: each pixel is
the mean of four. Two things pulled that mean down:

- The fraction was cut off, up to a whole step per level. With 8 bits per
  color a step is 1 of 255, with 5 bits it's 8 and with 4 bits 17, and it adds
  up over the levels.
- Of 565 textures, red and blue were read as `x*2/63`. A full 31 became 62/63,
  not 1. Green was read right, so grays turned green.

B rounds to the nearest value. With 4 bits, the mean often lies halfway
between two: such pixels take turns going up and down. Always up would only
turn the error around. It also reads 565 exactly.

The branch has a third fix the page doesn't show: `glGetTexImage` with
`GL_UNSIGNED_SHORT` returned black for every level but the first.

## What the page shows

- **4 BITS PER COLOR**: a tiled floor. On A it gets darker and browner toward
  the horizon.
- **5, 6, 5 BITS**: a gray tunnel. On A its far end is green.
- **8 BITS, 16 TIMES**: faint noise, scaled up 16 times by two texture units. A
  loss of 2 levels becomes one of 37: on A the ground darkens.
- **LEVEL BY LEVEL**: noise with 4, 5 and 8 bits, one square per level. Only the
  noise should fade. On A the color goes too.

The status line gives those losses, which should be about 0.

## Against native desktop GL

Mesa's GL is the one to compare with. Natively, B differs from it by 6,020 px,
by at most 16 levels: both round, but not the same pixels. A differs by 53,045
px and up to 58 levels.

Apple's GL cuts off 8 bit levels itself: its ground is as dark as A's (51 px
apart). Its 4 bit floor loses red: far away it's (170, 153, 119), B's is
(204, 153, 102), and the mean of the texture is (196, 147, 112).

## The frame time

No clear difference: 3.98 ms on both in Chrome, 4.2 and 4.1 ms natively on Mesa
iris.
