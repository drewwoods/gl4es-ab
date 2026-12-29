# gl4es upstreaming: running list

What's left out of the PRs to ptitSeb/gl4es on purpose, what's known to be
missing, and where each of gl-repl's gl4es patches stands. Branches named
here live in the gl4es fork (drewwoods/gl4es); `todo/*` branches are local
until pushed.

## gl-repl patch status

gl-repl applies its gl4es patches on a pinned upstream commit
(`scripts/web-deps.sh`). When a PR lands, gl-repl can move the pin to the
merge and drop the patches it carries.

| gl-repl patch | Upstream | Notes |
|---|---|---|
| rasterpos-perspective-divide | #517, merged | |
| bitmap-dirty-clear | #518, merged | |
| getter-client-state | #519, merged | rewritten: state kept in glstate, clamping and [0, INT_MAX] mapping fixed |
| getbooleanv-local-state | #519, merged | |
| pushattrib-gaps, pushattrib-texenv | #520, merged | split into five commits, same code |
| color-material-face | #521, merged | |
| point-smooth, point-size-batch | #522, merged | same code, plus a comment commit (TODOs) and the highp fix below, both new to gl-repl |
| accum-fbo | PR10 (`pr-10-accum`, 32af7041: rebased onto bc4314d8 after #531, patch-identical), next | **diverges**: drops the stray `names.txt` the patch adds, braces the probe's SHUT_LOGD if/else (gcc 14 -Wdangling-else: the else bound to SHUT_LOGD's inner if), then three new commits: `glClearAccum` clamps to [-1, 1] and `glGetIntegerv(GL_ACCUM_CLEAR_VALUE)` maps [-1, 1] onto [-INT_MAX, INT_MAX]; the RGBA16F probe no longer samples the texture it draws into (WebGL rejects the feedback loop, so in Chrome the buffer was always RGBA8 and `GL_ACCUM_RED_BITS` read 8; visible to gl-repl only where its deferred path falls back to the FBO); TODO comments (under Known gaps). Demo 10 with B1 (PR10 plus gl-repl's other four patches) is pixel-identical to PR10 alone. gl-repl A/B on 2026-10-27 (B1 = e3acd7c6; B2 = c779d056, PR10 without the deferred patches): no oracle regressions in either; the standard catalog (accumulation off) unchanged, 0 of 43; with 16 passes, B1 pixel-identical to gl-repl on all 43 AA and 12 Blur and Blur Cam captures, B2 different only at quantization (at most 889 px over 2.5 levels, peak 13), the RGBA16F FBO sum against the deferred shader sum; `GL_ACCUM_RED_BITS` 8 on gl-repl, 16 on B1 and B2. FPS (headless Chrome, Metal on M2, 16 passes, 3 to 5 runs): B1 equal to gl-repl within noise; B2 5-9% slower in every effect (logo AA 27.47 against 30.22, -9.1% or +3.3 ms/frame; cube AA -6.2%, Blur -7.9%, Blur Cam -5.1%), its best run below gl-repl's worst |
| accum-deferred-return, accum-deferred-scissor | PR11 (`pr-11-accum-deferred-return`, 0eb0233a), prepared; PR12 (`pr-12-accum-deferred-scissor`, 14c06185), not yet prepared. Both on PR10's 32af7041, with the commit messages from the cloud session's `claude/pr10-p13-delayed-accum-l2g0ag` (same code; trailers changed to Assisted-by, PR11's llvmpipe figure replaced by demo 11's Chrome measurement). **Diverges** from gl-repl's deferred-return: its first realize_accumenv call goes after PR10's probe bind-0 line, and the multisample TODO moved into `accum_snapshot()`. Demo 11 (A = PR10): B equals A against Apple; the deferred panels differ from A by at most 1 level; about 8% faster CPU time in Chrome | performance only; follow-up PRs after PR10. deferred-return conflicts with PR10 at the probe: its `realize_accumenv(a, a->program, a->uscale, 0.f)` goes after PR10's `gles_glBindTexture(GL_TEXTURE_2D, 0)` (resolved in cc25f3d0); scissor and the other patches apply cleanly. gl-repl measured +9.05% and +4.08% FPS (2026-08-24), but that baseline's FBO was RGBA8 in Chrome (the probe bug above). Against PR10's RGBA16F (2026-10-27), together they're worth 5-9% (+2.5 to 4 ms/frame on M2; see the accum-fbo row) |
| (new) accum-add-mult | PR13 (`pr-13-accum-add-mult`, 2abbd976, on PR12), prepared | **new code, not in gl-repl**: GL_ADD and GL_MULT, which gl-repl's accum-fbo leaves as TODO ("unused by the fixed-function apps hosted so far"). GL_MULT scales a pending deferred batch's weights, else blends a constant quad (dst × value); GL_ADD commits a pending batch, then blends the quad as dst + value, reverse-subtracting for a negative value. Changes gl-repl only where a program calls GL_ADD or GL_MULT. Demo 13: B matches Apple to the pixel in Chrome and natively on Mesa iris's GLES (A: 71,412 px). Rebase onto PR11/PR12 once they're prepared |
| polygon-line-drawarrays, polygon-line-quad-edges, edge-flag | #524, merged | **diverges**: a new fourth commit draws every quad-strip edge whatever the edge flag, as GL does (gl-repl A/B on 2026-10-20: 0 of 43 differ, no oracle regressions; a latent fix there, since gl-repl installs glEdgeFlag as the GLU tessellator's edge-flag callback and never resets it, so a quad strip drawn under vertex outlines or hidden-line mode after a tessellation would lose its edges), and a fifth adds TODO comments only (edge-flag gaps, under Known gaps); drawarrays expansion is Emscripten-only and no longer zeroes a renderlist_t per draw (both invisible to gl-repl, which is web-only); edge-flag drops the `gl4es_edgeflag_test_*` hooks, so gl-repl's `packaging/web/bench/gl4es_edge_flag.c` needs another way to check the edge-flag allocation when it fast-forwards: only `test_fill_prebegin_capacity` uses the hooks; plan is to drop its capacity assertion and keep the coverage check (user decides at the fast-forward). gl-repl A/B with its remaining stack on PR07: 0 of 43 catalog examples differ, no oracle regressions |
| polygon-offset-line | #525, merged | **diverges**: a second commit adds TODO comments only (four gaps, under Known gaps); factor/units live in `glstate` instead of the `gl4es_mirror_polygon_offset_*` globals, the startup glGetError drain is bounded (16 tries), and its glLineWidth hunk and `gl4es_mvp_load_identity()` moved to PR09 (combined code after PR09 is unchanged); none of it is visible to gl-repl. gl-repl A/B (with PR09): 0 of 43 catalog examples differ from gl-repl's patch |
| line-width-quads | PR09 (`pr-09-line-width`, e83e92d7: rebased onto c1d7d014 after #525 to #530, then subjects reworded and comments edited), next | gl-repl's code as its first commit (plus PR08's moved glLineWidth hunk), then **two new commits**: wide lines widened along the minor axis as GL specifies (visible in gl-repl: diagonal wide lines get thinner, ends axis-aligned), and quads used only where the driver's largest width is 1 (invisible on the web). gl-repl A/B on 2026-10-15 (B = PR09 tip plus the accum patches): no oracle regressions, render bench unchanged; commit 1 alone is pixel-identical to gl-repl's patch (0 of 43); the tip changes 27 of 43 examples, all from commit 2: diagonal wide lines thinner by about cos(angle) (0.83 measured against 0.87 expected on the logo's 30° outline), horizontal and vertical lines unchanged. Example 3's red X axis is coplanar with the disc, so its depth tie flips; neither is more correct. Port note from PR07 still applies: it didn't apply on top of PR07: its `} /* !wide_drew */` closing brace in listdraw.c must now go just before PR07's `if (use_line_arrays && line_arrays == &transient_line_arrays)` guard around `clear_line_arrays()`, so the clear stays outside the wide-line block; regenerate gl-repl's patch with that when it moves past PR07 |

#522 adds code gl-repl doesn't have: `src/gl: Compute the fixed-function
eye-space position in highp`. It changes nothing in gl-repl's web catalog
(Chrome runs mediump at 32 bits).

## Deferred fixes, with code ready

- **GL_POINT_SIZE_MAX starts at 32** instead of the implementation's largest
  point size; a TODO at the default in `glstate.c` says so. Branch
  `todo/point-size-max` (61f1dc62, on PR06's tip 05b7cc4b, so it
  fast-forwards): the default becomes the driver's GL_ALIASED_POINT_SIZE_RANGE maximum, asked for
  lazily without the hardware test, falling back to 32. Checked against
  NVIDIA, Mesa radeonsi/iris and Apple; 0 px change in gl-repl's catalog.
  Dropped from PR06 to keep it to gl-repl's tested behaviour. Needs the
  highp fix first: before it, NaN point sizes were hidden by the 32 cap.
- **GL_POINT_SMOOTH coverage** fades a fixed 15% of the radius and is applied
  after the alpha test; GL covers each pixel by its part inside the circle,
  before the alpha test (GL 2.1 3.12, 4.1.4). A TODO in `fpe_shader.c`
  describes it. Branch `todo/point-smooth-coverage` (953d72ad, on d1cb948b,
  before PR06's comment commit, so rebasing it means dropping that TODO)
  has the fix: `clamp(0.5 + r - d, 0, 1)` in pixels, from the point size in
  a varying. Measured coverage matches Apple's GL; demo 06's README has the
  numbers. Dropped because it changes the edge of every smooth point in
  gl-repl's scenes (23 of 43 examples). Don't use Mesa's
  `nir_lower_point_smooth` formula (`clamp(r - d)`): it makes 2-5 px points
  30-70% too faint.

## Known gaps in landed PRs

- #517 rasterpos (TODOs in the code): glDrawPixels ignores the raster-position
  valid flag; glWindowPos3f still invalidates negative coordinates (#495);
  GL_CURRENT_RASTER_POSITION_VALID isn't queryable.
- #519 getters: glViewport/glScissor drop a negative origin from the tracked
  state (#495), so glGet returns the previous box. glGetBooleanv's
  multi-value pnames, and most enable flags (GL_BLEND, GL_DEPTH_TEST, ...) in
  every glGet*, still go to the driver, though glIsEnabled answers them
  locally.
- #520 glPushAttrib: GL_POLYGON_BIT's polygon smooth/stipple enables and
  offset factor/units aren't tracked; GL_COMBINE texenv settings aren't saved;
  on a GLES1 backend clip-plane equations aren't restored.
- #521 color material: glColor inside glBegin/glEnd while compiling a display
  list already updates the current color, and now the tracked material too.
- #524 polygon-mode lines: a batch that mixes separate triangles or quads
  with a triangle strip or fan loses all its edge flags (it falls back to
  the edge list without them), and glEdgeFlagPointer (edge flags in vertex arrays) is still a stub.
  Two more from a review of the edge-flag commit, each reproduced in
  Chrome against desktop GL and shown in demo 07 (rows LIST FLAG and LIST
  POP), left as gl-repl has them, with a TODO at each in PR07's last
  commit:
  - A display list with geometry but no glEdgeFlag records the flag current
    at compile time (`listrl.c`), so glEdgeFlag before glCallList has no
    effect: compiled under GL_FALSE, it stays invisible, and compiled under
    GL_TRUE it can't be hidden.
  - glCallList sets GL_EDGE_FLAG to the list's last flag after it runs
    (`gl4es.c`), overwriting a glPopAttrib(GL_CURRENT_BIT) restore inside
    the list, which also hides edges in later draws. Flag changes should be
    replayed in command order instead.
  A third, quad strips hiding their edges under glEdgeFlag(GL_FALSE), is
  fixed in PR07 (new to gl-repl). Mesa's desktop GL (radeonsi, iris,
  llvmpipe) has the same bug; Apple's and NVIDIA's (Quadro K1200, 580.173)
  don't.
- PR08 polygon offset for lines: only `units` is applied to lines, not the
  slope-dependent `factor`; GL_POLYGON_OFFSET_POINT isn't tracked. Four
  more from a review, each reproduced in WebGL2 against desktop GL and left
  as gl-repl has them, with a TODO at each in PR08's second commit:
  - The bias is applied to clip-space z, so it also moves the near and far
    clip planes: a triangle on the near plane loses its outline under
    glPolygonOffset(0, -32) (0 px vs 268). GL offsets depth after clipping,
    and clamps it (GL 2.1 3.5.5). Only lines within the offset of a plane
    are affected.
  - The bias is in the projection matrix, so a program that writes
    gl_Position without it (gl_Position = gl_Vertex) gets no offset.
  - The depth bits are probed once, from the first framebuffer. On another
    with a different depth size the offset is wrong by the difference: 256
    times too small going from 24 to 16 bits (the outlines z-fight again),
    256 times too large from 16 to 24 (hidden edges show through).
  - The probe drains the driver's error flags first, so on Emscripten,
    where it runs on the first glViewport, an error the application hadn't
    read yet is lost (glDepthFunc(0), glViewport, glGetError gives
    GL_NO_ERROR). gl-repl's drain is unbounded but has the same effect.
- PR10 accumulation buffer (TODOs in the code, in its last commit):
  GL_ADD and GL_MULT do nothing (demo 10's TRAIL panel; PR13 implements
  them); glAccum and
  glClearAccum aren't recorded in display lists, and while a list is
  compiled glAccum draws at once with its own state calls recorded into the
  list; the framebuffer copy is RGB, so a read buffer's alpha is lost; GLES
  3 refuses to copy from a multisampled read framebuffer, so natively a
  multisampled window gets nothing from GL_ACCUM and GL_LOAD (WebGL
  resolves it); the color mask applies when the accumulation buffer is
  cleared, though GL doesn't mask it.
- PR09 wide lines: emulated widths stop at 64 px, GL_LINE_SMOOTH isn't
  applied to the quads, lighting and fog are disabled while they're drawn,
  and with a clip plane enabled wide lines are still
  one pixel wide on WebGL. Natively, gl4es's wide lines (drawn by the GLES
  driver) differ from the same machine's desktop GL by about 330 px on demo
  09, before and after PR09.

## Found while testing, not fixed

- **glBitmap just under an integer raster position.** raster.c truncates
  the raster position (`int ry = glstate->raster.rPos.y-yorig`), where
  Mesa adds 0.0001 before flooring, "to satisfy conformance tests (matches
  SGI's OpenGL)". glOrtho(0, 480, 0, 360) puts y = 80 at 79.999992 in
  float, so demo 09's POLYGON MODE label is a pixel lower than on Mesa and
  NVIDIA: 332 px against each, natively too. Apple's GL floors as gl4es
  does. A one-line fix (x as well as y).
- **mediump in fixed-function vertex shaders.** gl4es gives its generated
  shaders a mediump default (`wanthighp = !fpeShader` in shaderconv.c),
  vertex shaders included. PR06 makes the eye-space position and the point
  distance highp; other values computed from eye-space positions (lighting
  vectors, fog distance, clip-plane distances) can still overflow past 256
  units on drivers that run mediump as fp16 (NVIDIA, radeonsi, mobile GPUs).
  Making the whole vertex shader highp needs care: uniforms shared with the
  fragment shader must keep matching precision.
- **A 2D texture's own mipmap levels are replaced.** `realize_textures`
  calls glGenerateMipmap at the first draw even if the program has loaded
  every level itself, whether it set the filter before or after them. A 64x64
  texture at 200 with its smaller levels at 100, drawn 5 px wide, reads 200 in
  Chrome and natively on Mesa iris; Apple and Mesa give 100. The call also
  goes to whichever unit the driver is on, not always the texture's (PR14
  fixes that part). glTexImage2D sets `mipmap_done` at the last level only if
  `mipmap_need` is already set, which it isn't before the first draw. Dropping
  that condition gave 100 in Chrome, tried on PR14 and PR18 together. PR14
  does it for 3D textures; for 2D it affects every program that loads its own
  levels, so it needs its own PR and a gl-repl A/B.
- **PR14 and PR19 conflict** in `realize_textures`: both choose a unit's
  texture from its own enables and leave cube maps out of the mipmap
  generation. Whichever lands second needs a rebase. PR19 on PR14 still adds
  the `bound_changed` update when a cube map is bound: without it, only the
  first of several on a unit gets its filter.
- **Dead Travis badge in README.md.** Line 6 links
  `https://api.travis-ci.org/ptitSeb/gl4es.png`, which hasn't loaded since
  travis-ci.org shut down in 2021. Remove the line, as a tiny standalone PR.
  Ask ptitSeb whether `.travis.yml` should go too. GitHub Actions with a
  new badge would be a bigger proposal, so raise it in an issue first.
- **PR14 and PR25 conflict** in `gl4es_glTexParameterfv`: PR14 has PR25's fix as
  a part of its 3D textures. Keep either side.
- **`quarter_pixel` reads 4 of its 16 pixels** for 565 and 5551 textures (its
  loops end at `ii<4`) and averages 12 uninitialized ones. Only `LIBGL_SHRINK`
  modes that quarter a texture use it. From reading the code, not run.
- **565 to 8 bits per color comes out dark.** `remap_pixel` reads red and blue as
  `x*2/63`, so a full 31 becomes 251, not 255. PR23 fixes the same in the
  mipmaps. From reading the code, not run.
- **PR11 and PR12, from a review before they're proposed.** 43 checks in
  Chrome with known results: PR10 passes all, PR11 fails two, PR12 one. PR13
  has the same code for the second and third.
  - PR11: GL_RETURN under a different scissor box than the batch's draws into
    the program's viewport instead of the whole window. The commit of the
    batch comes after `pushViewport`, and its `popViewport` restores the
    program's viewport; they don't nest. PR12 fixes it by accident.
  - PR11 and PR12: in the same case GL_RETURN ignores glColorMask, because the
    commit sets the mask to all true first.
  - PR12: with scissor boxes of different sizes in a frame, the snapshot
    textures are deleted and made again each time. Two boxes, 8 passes each:
    4.7 ms, against 2.2 ms on PR11 and 2.7 ms on PR10.
  - Tried on PR11, all three fixed: textures of the window's size, only the
    scissor box copied, to its own place in them; the commit before
    `pushViewport`; the mask set and restored with the driver's glColorMask.
    43 of 43 pass, and the two boxes take 2.3 ms.
  - PR11 and PR12 don't speed up glClear(GL_ACCUM_BUFFER_BIT) followed by
    GL_ACCUMs, only batches that start with GL_LOAD.
- **A quad strip of one quad isn't drawn.** `adjust_vertices` in `gl4es.c`
  tests `nb>4` for GL_QUAD_STRIP, where its comment says "at least 4". With 4
  vertices nothing appears, in a display list or not. Seen in Chrome; Apple's
  GL draws it. One character, its own PR.
- **Stippled line loops in a display list** don't match the same loops drawn
  directly, in Chrome, before and after PR28. Not looked into further.
- **Vertices from glBegin in a display list are uploaded on every call.** Since
  dfd54c5b glBegin sets `use_vbo_array = 2`, also while compiling, so
  `list2VBO` never puts them in a buffer. PR28 keeps it that way. Leaving the
  flag at 0 while compiling would use a buffer again. From reading the code,
  not tried.
- **Evaluators, besides PR16.** Each checked in Chrome against Apple's GL,
  except as noted:
  - After a mesh with GL_MAP2_COLOR_4 or evaluated normals, drawn directly,
    the last evaluated color or normal becomes the current one. PR16 restores
    them after a mesh in a list.
  - glEvalMesh2(GL_LINE) draws all lines of the second direction as one
    strip, so a diagonal joins each line to the next.
  - glEvalMesh2 without a vertex map raises GL_INVALID_ENUM; GL draws
    nothing.
  - glEvalMesh1 steps wrongly: glMapGrid1 doesn't set the step, and the 1D
    grid shares storage with the 2D one. The 1D calls aren't recorded in
    display lists either (from reading the code).
  - glEvalCoord2 in a list is evaluated while compiling, so the map has to
    be enabled then.
- **Crash at exit with display lists alive.** `close_gl4es` frees the lists,
  and for one whose indices are in a buffer `deleteSingleBuffer` reads
  `glstate`, which is NULL by then. Seen natively with ASan, before and after
  PR16. Demo 28's A crashes this way on Linux without ASan too, so
  `build.sh 28-list-quads native` stops before its timings.

## gl4es-ab harness

- On zen3 (NVIDIA), the native target left A's and B's screenshots as PPM
  while the reference converted to PNG.
- gl4es A/B natively on macOS would need a GLES2 driver: ANGLE's libEGL and
  libGLESv2 over Metal. Only the desktop-GL reference runs there now.
- An NVIDIA reference for demo 10 needs a GLX context with an accumulation
  buffer (EGL configs have none) and an X display on zen3 or pentiumd. Mesa
  can't give one: none of iris's 992 GLX configs has an accumulation buffer.
- Each A/B page times both sides on load, pausing one at a time for about
  20 s. A paused side keeps its last frame, so freezing or hovering a
  native reference in that time compares a stale frame of an animated
  demo. Static demos (01-09) don't show it.
