#ifndef __RENDERER__H__
#define __RENDERER__H__

#include <stdint.h>
#include <stddef.h>
#include "../../third_party/onedraw/onedraw.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "../../third_party/vmem.h"
#ifdef __cplusplus
}
#endif
#include "../system/aabb.h"
#include "../system/vec2.h"

#define RENDERER_FONT_SIZE (22.5f)
#define RENDERER_OUTLINE_WIDTH (1.f)
#define RENDERER_CANVAS_WIDTH (1920.f)
#define RENDERER_CANVAS_HEIGHT (1080.f)

enum primitive_fillmode
{
    fill_solid = 0,
    fill_outline = 1,
    fill_hollow = 2,
    fill_last = 3
};

static inline draw_color draw_color_rgba(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    return ((uint32_t)alpha<<24) | ((uint32_t)blue<<16) | ((uint32_t)green<<8) | (uint32_t)red;
}

static inline draw_color draw_color_rgb(uint32_t rgb, uint8_t alpha)
{
    return ((uint32_t)alpha<<24) | (rgb&0x00ffffff);
}

static inline draw_color draw_color_with_alpha(draw_color color, uint8_t alpha)
{
    return ((uint32_t)alpha<<24) | (color&0x00ffffff);
}

static inline draw_color draw_color_from_float(float red, float green, float blue, float alpha)
{
    return draw_color_rgba((uint8_t)(red * 255.f), (uint8_t)(green * 255.f), (uint8_t)(blue * 255.f), (uint8_t)(alpha * 255.f));
}

struct renderer;

#ifdef __cplusplus
extern "C" {
#endif

struct renderer* renderer_init(struct linear_allocator* alloc, void* device, uint32_t framebuffer_width, uint32_t framebuffer_height);
void renderer_resize(struct renderer* r, uint32_t framebuffer_width, uint32_t framebuffer_height);
vec2 renderer_framebuffer_to_canvas(struct renderer* r, vec2 framebuffer_pos);
void renderer_begin_frame(struct renderer* r);
void renderer_end_frame(struct renderer* r);
// Captures the current frame into out_pixels (framebuffer_width * framebuffer_height * 4 BGRA bytes).
// Must be called after renderer_end_frame and before renderer_flush.
void renderer_take_screenshot(struct renderer* r, void* out_pixels);
void renderer_flush(struct renderer* r, void* drawable);
void renderer_terminate(struct renderer* r);

void renderer_set_clear_color(struct renderer* r, draw_color color);
void renderer_set_cliprect(struct renderer* r, float min_x, float min_y, float max_x, float max_y);
void renderer_set_cliprect_relative(struct renderer* r, aabb const* box);
void renderer_pop_clip(struct renderer* r);
void renderer_set_culling_debug(struct renderer* r, bool b);

void renderer_begin_combination(struct renderer* r, float smooth_value, bool outline);
void renderer_end_combination(struct renderer* r);

void renderer_draw_disc(struct renderer* r, vec2 center, float radius, float thickness, enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_orientedbox(struct renderer* r, vec2 p0, vec2 p1, float width, float roundness, float thickness,
                              enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_line(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color);
void renderer_draw_arrow(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color);
void renderer_draw_arrow_solid(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color);
void renderer_draw_doublearrow(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color);
void renderer_draw_doublearrow_solid(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color);
void renderer_draw_ellipse(struct renderer* r, vec2 p0, vec2 p1, float width, float thickness,
                           enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_triangle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float roundness, float thickness,
                            enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_pie(struct renderer* r, vec2 center, vec2 point, float aperture, float thickness, enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_arc(struct renderer* r, vec2 center, vec2 direction, float aperture, float radius, float thickness,
                       enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_arc_from_circle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float thickness,
                                   enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_trapezoid(struct renderer* r, vec2 p0, vec2 p1, float radius0, float radius1, float roundness,
                             float thickness, enum primitive_fillmode fillmode, draw_color color);
void renderer_draw_box(struct renderer* r, float x0, float y0, float x1, float y1, draw_color color);
void renderer_draw_rounded_box(struct renderer* r, float x0, float y0, float x1, float y1, float radius, draw_color color);
void renderer_draw_aabb(struct renderer* r, aabb box, draw_color color);
void renderer_draw_text(struct renderer* r, float x, float y, const char* text, draw_color color);
vec2 renderer_canvas_size(struct renderer* r);
float renderer_text_width_view(struct renderer* r, const char* text, size_t length, enum od_font font, float size);
float renderer_text_line_height(struct renderer* r, enum od_font font, float size);
void renderer_draw_text_view(struct renderer* r, float x, float y, const char* text, size_t length, enum od_font font, float size, draw_color color);

#ifdef __cplusplus
}
#endif

#endif
