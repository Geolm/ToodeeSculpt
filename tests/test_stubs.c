#include "../src/renderer/renderer.h"
#include "../src/mouse_cursors.h"

// Link-only stubs: primitive.c references the renderer but the name/serialization tests never draw.
void renderer_begin_combination(struct renderer* r, float smooth_value, bool outline) { (void)r; (void)smooth_value; (void)outline; }
void renderer_end_combination(struct renderer* r) { (void)r; }
void renderer_draw_aabb(struct renderer* r, aabb box, draw_color color) { (void)r; (void)box; (void)color; }
void renderer_draw_arc(struct renderer* r, vec2 center, vec2 direction, float aperture, float radius, float thickness,
                       enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)center; (void)direction; (void)aperture; (void)radius; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_disc(struct renderer* r, vec2 center, float radius, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)center; (void)radius; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_ellipse(struct renderer* r, vec2 p0, vec2 p1, float width, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)p0; (void)p1; (void)width; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_line(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color) { (void)r; (void)p0; (void)p1; (void)width; (void)color; }
void renderer_draw_orientedbox(struct renderer* r, vec2 p0, vec2 p1, float width, float roundness, float thickness,
                               enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)p0; (void)p1; (void)width; (void)roundness; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_pie(struct renderer* r, vec2 center, vec2 point, float aperture, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)center; (void)point; (void)aperture; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_trapezoid(struct renderer* r, vec2 p0, vec2 p1, float radius0, float radius1, float roundness, float thickness,
                             enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)p0; (void)p1; (void)radius0; (void)radius1; (void)roundness; (void)thickness; (void)fillmode; (void)color;
}
void renderer_draw_triangle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float roundness, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)p0; (void)p1; (void)p2; (void)roundness; (void)thickness; (void)fillmode; (void)color;
}

void renderer_set_cliprect_relative(struct renderer* r, aabb const* box) { (void)r; (void)box; }
void renderer_pop_clip(struct renderer* r) { (void)r; }
void renderer_set_culling_debug(struct renderer* r, bool b) { (void)r; (void)b; }
void renderer_draw_box(struct renderer* r, float x0, float y0, float x1, float y1, draw_color color)
{
    (void)r; (void)x0; (void)y0; (void)x1; (void)y1; (void)color;
}
void renderer_draw_arc_from_circle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    (void)r; (void)p0; (void)p1; (void)p2; (void)thickness; (void)fillmode; (void)color;
}
void mouse_cursor_set(enum mouse_cursor_type cursor) { (void)cursor; }
void mouse_cursor_default(void) {}

void sapp_set_clipboard_string(const char* string) { (void)string; }

#include "../src/system/nfd.h"
nfdresult_t NFD_OpenDialog(const nfdchar_t* filterList, const nfdchar_t* defaultPath, nfdchar_t** outPath)
{
    (void)filterList; (void)defaultPath; (void)outPath;
    return NFD_CANCEL;
}
nfdresult_t NFD_SaveDialog(const nfdchar_t* filterList, const nfdchar_t* defaultPath, nfdchar_t** outPath)
{
    (void)filterList; (void)defaultPath; (void)outPath;
    return NFD_CANCEL;
}
const char* NFD_GetError(void) { return "stubbed"; }
