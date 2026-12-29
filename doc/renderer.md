# Renderer

2D rendering is provided by [onedraw](https://github.com/Geolm/onedraw), vendored in `third_party/onedraw/`
(upstream `lib/` folder, commit `f8e2abf`, version 3.11.0; `shaders.h` regenerated with a 15.0 deployment target).

`src/renderer/Renderer.cpp` is a thin adapter over the onedraw C API:

* the viewport (1920x1080) is the onedraw canvas; the window is created with sokol_app (`high_dpi = true`) at 2/3 of the canvas size
  (1280x720 points), so the framebuffer is 1280x720 @1x or 2560x1440 @2x and the canvas is mapped onto it by onedraw with a uniform scale.
  The framebuffer size is set with `od_resize()` on init and on `SAPP_EVENTTYPE_RESIZED`; mouse positions are converted back to canvas coordinates
  with `renderer_framebuffer_to_canvas()`
* `renderer_begin_combination()` maps to `od_begin_group()` (smooth blend, optional outline) and `renderer_end_combination()` to `od_end_group()` —
  onedraw groups only blend, there is no subtractive or intersection operator
* fill modes map to solid / ring (`od_draw_ring`, `od_draw_oriented_rect`, `od_draw_ellipse_ring`, `od_draw_triangle_ring`, `od_draw_sector_ring`) draws;
  hollow uses the `_ring` variant when one exists, otherwise edge capsules (trapezoid)
* pie maps to `od_draw_sector()` / `od_draw_sector_ring()`; trapezoid is simulated with `od_draw_polygon()` (hollow uses edge capsules)
* clips use `od_canvas_cliprect()` / `od_pop_clip()`; `renderer_end_frame()` pops any leftover clip before `od_end_frame()`

The pre-build step (`binarize`) only embeds `src/shaders/shadertoy_boilerplate.glsl` for the Shadertoy export.
