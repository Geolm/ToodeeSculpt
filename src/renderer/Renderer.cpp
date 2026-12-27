#include "renderer.h"
#include "../system/microui.h"
#include "../system/format.h"
#include "../system/arc.h"
#include "../system/log.h"

#include <string.h>

struct renderer
{
    struct onedraw* od {nullptr};
    uint32_t framebuffer_width {0};
    uint32_t framebuffer_height {0};
    float canvas_height {RENDERER_CANVAS_HEIGHT};
    uint32_t clip_depth {0};
    float clip_min_x {0.f};
    float clip_min_y {0.f};
    float clip_max_x {0.f};
    float clip_max_y {0.f};
};

//-----------------------------------------------------------------------------------------------------------------------------
static void renderer_log(const char* string)
{
    log_error("%s", string);
}

//----------------------------------------------------------------------------------------------------------------------------
struct renderer* renderer_init(struct linear_allocator* alloc, void* device, uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    renderer* r = (renderer*) linear_alloc(alloc, sizeof(renderer));
    if (r == nullptr)
        return nullptr;

    memset(r, 0, sizeof(*r));

    void* buffer = linear_alloc(alloc, od_min_memory_size());
    if (buffer == nullptr)
        return nullptr;

    onedraw_def def =
    {
        .preallocated_buffer = buffer,
        .metal_device = device,
        .viewport_width = (uint32_t)RENDERER_CANVAS_WIDTH,
        .viewport_height = (uint32_t)RENDERER_CANVAS_HEIGHT,
        .log_func = renderer_log,
        .srgb_backbuffer = true,
    };

    r->od = od_init(&def);
    if (r->od == nullptr)
        return nullptr;

    od_set_canvas(r->od, 0.f, 0.f, RENDERER_CANVAS_WIDTH, RENDERER_CANVAS_HEIGHT);
    renderer_resize(r, framebuffer_width, framebuffer_height);
    od_set_clear_color(r->od, draw_color_rgb(0x292a30, 255));
    return r;
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_resize(struct renderer* r, uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    r->framebuffer_width = framebuffer_width;
    r->framebuffer_height = framebuffer_height;
    if (framebuffer_width > 0 && framebuffer_height > 0)
        r->canvas_height = RENDERER_CANVAS_WIDTH * (float)framebuffer_height / (float)framebuffer_width;
    od_resize(r->od, framebuffer_width, framebuffer_height);
}

//----------------------------------------------------------------------------------------------------------------------------
vec2 renderer_framebuffer_to_canvas(struct renderer* r, vec2 framebuffer_pos)
{
    if (r->framebuffer_width == 0 || r->framebuffer_height == 0)
        return framebuffer_pos;
    return (vec2) { framebuffer_pos.x * RENDERER_CANVAS_WIDTH / (float)r->framebuffer_width,
                    framebuffer_pos.y * r->canvas_height / (float)r->framebuffer_height };
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_begin_frame(struct renderer* r)
{
    r->clip_depth = 0;
    od_begin_frame(r->od);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_end_frame(struct renderer* r)
{
    while (r->clip_depth > 0)
    {
        od_pop_clip(r->od);
        r->clip_depth--;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_flush(struct renderer* r, void* drawable)
{
    od_end_frame(r->od, drawable);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_debug_interface(struct renderer* r, struct mu_Context* gui_context)
{
    od_stats stats;
    od_get_stats(r->od, &stats);

    if (mu_header_ex(gui_context, "Renderer", MU_OPT_EXPANDED))
    {
        mu_layout_row(gui_context, 2, (int[]) { 150, -1 }, 0);
        mu_text(gui_context, "frame count");
        mu_text(gui_context, format("%d", stats.frame_index));
        mu_text(gui_context, "draw cmd");
        mu_text(gui_context, format("%d", stats.num_draw_cmd));
        mu_text(gui_context, "peak cmd");
        mu_text(gui_context, format("%d", stats.peak_num_draw_cmd));
        mu_text(gui_context, "gpu memory");
        mu_text(gui_context, format("%d kb", (uint32_t)(stats.gpu_memory_usage>>10)));
        mu_text(gui_context, "gpu time");
        mu_text(gui_context, format("%2.2f ms", stats.gpu_time_ms));
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_terminate(struct renderer* r)
{
    if (r->od != nullptr)
        od_terminate(r->od);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_set_clear_color(struct renderer* r, draw_color color)
{
    od_set_clear_color(r->od, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_set_cliprect(struct renderer* r, float min_x, float min_y, float max_x, float max_y)
{
    if (r->clip_depth > 0 && r->clip_min_x == min_x && r->clip_min_y == min_y && r->clip_max_x == max_x && r->clip_max_y == max_y)
        return;

    if (r->clip_depth > 0)
        od_pop_clip(r->od);

    od_canvas_cliprect(r->od, min_x, min_y, max_x, max_y);
    r->clip_depth = 1;
    r->clip_min_x = min_x;
    r->clip_min_y = min_y;
    r->clip_max_x = max_x;
    r->clip_max_y = max_y;
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_set_cliprect_relative(struct renderer* r, aabb const* box)
{
    renderer_set_cliprect(r, box->min.x, box->min.y, box->max.x, box->max.y);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_pop_clip(struct renderer* r)
{
    if (r->clip_depth > 0)
    {
        od_pop_clip(r->od);
        r->clip_depth--;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_set_culling_debug(struct renderer* r, bool b)
{
    od_set_culling_debug(r->od, b);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_begin_combination(struct renderer* r, float smooth_value, bool outline)
{
    od_begin_group(r->od, true, smooth_value, outline ? RENDERER_OUTLINE_WIDTH : 0.f);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_end_combination(struct renderer* r)
{
    od_end_group(r->od, 0xff000000);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_disc(struct renderer* r, vec2 center, float radius, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    if (fillmode == fill_hollow)
        od_draw_ring(r->od, center.x, center.y, radius, thickness, color);
    else
    {
        od_draw_disc(r->od, center.x, center.y, radius, color);
        if (fillmode == fill_outline)
            od_draw_ring(r->od, center.x, center.y, radius, RENDERER_OUTLINE_WIDTH * 2.f, 0xff000000);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_orientedbox(struct renderer* r, vec2 p0, vec2 p1, float width, float roundness, float thickness,
                              enum primitive_fillmode fillmode, draw_color color)
{
    if (fillmode == fill_hollow)
        od_draw_oriented_rect(r->od, p0.x, p0.y, p1.x, p1.y, width, roundness, thickness, color);
    else
    {
        od_draw_oriented_box(r->od, p0.x, p0.y, p1.x, p1.y, width, roundness, color);
        if (fillmode == fill_outline)
            od_draw_oriented_rect(r->od, p0.x, p0.y, p1.x, p1.y, width, roundness, RENDERER_OUTLINE_WIDTH * 2.f, 0xff000000);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_line(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color)
{
    od_draw_line(r->od, p0.x, p0.y, p1.x, p1.y, width, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_arrow(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color)
{
    float ratio = float_min((width * 3.f) / vec2_distance(p0, p1), 0.15f);
    vec2 delta = vec2_scale(vec2_sub(p0, p1), ratio);
    vec2 arrow_edge0 = vec2_add(p1, vec2_add(delta, vec2_skew(delta)));
    vec2 arrow_edge1 = vec2_add(p1, vec2_sub(delta, vec2_skew(delta)));

    renderer_draw_line(r, p0, p1, width, color);
    renderer_draw_line(r, p1, arrow_edge0, width, color);
    renderer_draw_line(r, p1, arrow_edge1, width, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_arrow_solid(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color)
{
    float ratio = float_min((width * 3.f) / vec2_distance(p0, p1), 0.15f);
    vec2 delta = vec2_scale(vec2_sub(p0, p1), ratio);
    vec2 arrow_edge0 = vec2_add(p1, vec2_add(delta, vec2_skew(delta)));
    vec2 arrow_edge1 = vec2_add(p1, vec2_sub(delta, vec2_skew(delta)));

    renderer_draw_line(r, p0, vec2_add(p1, delta), width, color);
    renderer_draw_triangle(r, p1, arrow_edge0, arrow_edge1, 0.f, 0.f, fill_solid, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_doublearrow(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color)
{
    float ratio = float_min((width * 3.f) / vec2_distance(p0, p1), 0.15f);
    vec2 delta = vec2_scale(vec2_sub(p0, p1), ratio);
    vec2 arrow_edge0 = vec2_add(p1, vec2_add(delta, vec2_skew(delta)));
    vec2 arrow_edge1 = vec2_add(p1, vec2_sub(delta, vec2_skew(delta)));

    renderer_draw_line(r, p0, p1, width, color);
    renderer_draw_line(r, p1, arrow_edge0, width, color);
    renderer_draw_line(r, p1, arrow_edge1, width, color);

    arrow_edge0 = vec2_sub(p0, vec2_add(delta, vec2_skew(delta)));
    arrow_edge1 = vec2_sub(p0, vec2_sub(delta, vec2_skew(delta)));
    renderer_draw_line(r, p0, arrow_edge0, width, color);
    renderer_draw_line(r, p0, arrow_edge1, width, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_doublearrow_solid(struct renderer* r, vec2 p0, vec2 p1, float width, draw_color color)
{
    float ratio = float_min((width * 3.f) / vec2_distance(p0, p1), 0.15f);
    vec2 delta = vec2_scale(vec2_sub(p0, p1), ratio);
    vec2 arrow_edge0 = vec2_add(p1, vec2_add(delta, vec2_skew(delta)));
    vec2 arrow_edge1 = vec2_add(p1, vec2_sub(delta, vec2_skew(delta)));

    renderer_draw_line(r, vec2_sub(p0, delta), vec2_add(p1, delta), width, color);
    renderer_draw_triangle(r, p1, arrow_edge0, arrow_edge1, 0.f, 0.f, fill_solid, color);

    arrow_edge0 = vec2_sub(p0, vec2_add(delta, vec2_skew(delta)));
    arrow_edge1 = vec2_sub(p0, vec2_sub(delta, vec2_skew(delta)));
    renderer_draw_triangle(r, p0, arrow_edge0, arrow_edge1, 0.f, 0.f, fill_solid, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_ellipse(struct renderer* r, vec2 p0, vec2 p1, float width, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    if (fillmode == fill_hollow)
        od_draw_ellipse_ring(r->od, p0.x, p0.y, p1.x, p1.y, width, thickness, color);
    else
    {
        od_draw_ellipse(r->od, p0.x, p0.y, p1.x, p1.y, width, color);
        if (fillmode == fill_outline)
            od_draw_ellipse_ring(r->od, p0.x, p0.y, p1.x, p1.y, width, RENDERER_OUTLINE_WIDTH * 2.f, 0xff000000);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_triangle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float roundness, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    float vertices[6] = { p0.x, p0.y, p1.x, p1.y, p2.x, p2.y };
    if (fillmode == fill_hollow)
        od_draw_triangle_ring(r->od, vertices, roundness, thickness, color);
    else
    {
        od_draw_triangle(r->od, vertices, roundness, color);
        if (fillmode == fill_outline)
            od_draw_triangle_ring(r->od, vertices, roundness, RENDERER_OUTLINE_WIDTH * 2.f, 0xff000000);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_pie(struct renderer* r, vec2 center, vec2 point, float aperture, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    vec2 direction = vec2_sub(point, center);
    float radius = vec2_normalize(&direction);
    if (radius <= 0.f || aperture <= 0.f)
        return;

    float start_angle = vec2_atan2(direction) - aperture;
    float sweep_angle = aperture * 2.f;
    if (fillmode == fill_hollow)
        od_draw_sector_ring(r->od, center.x, center.y, radius, start_angle, sweep_angle, thickness, color);
    else
    {
        od_draw_sector(r->od, center.x, center.y, radius, start_angle, sweep_angle, color);
        if (fillmode == fill_outline)
            od_draw_sector_ring(r->od, center.x, center.y, radius, start_angle, sweep_angle, RENDERER_OUTLINE_WIDTH * 2.f, 0xff000000);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_arc(struct renderer* r, vec2 center, vec2 direction, float aperture, float radius, float thickness,
                       enum primitive_fillmode fillmode, draw_color color)
{
    (void) fillmode;
    od_draw_arc(r->od, center.x, center.y, direction.x, direction.y, aperture, radius, thickness, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_arc_from_circle(struct renderer* r, vec2 p0, vec2 p1, vec2 p2, float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    vec2 center, direction;
    float aperture, radius;
    arc_from_points(p0, p1, p2, &center, &direction, &aperture, &radius);

    if (radius < 0.f)
    {
        renderer_draw_orientedbox(r, p0, p2, thickness, 0.f, 0.f, fill_solid, color);
        return;
    }

    renderer_draw_arc(r, center, direction, aperture, radius, thickness, fillmode, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_trapezoid(struct renderer* r, vec2 p0, vec2 p1, float radius0, float radius1, float roundness,
                             float thickness, enum primitive_fillmode fillmode, draw_color color)
{
    if (vec2_similar(p0, p1, vec2_relative_epsilon(vec2_max(p0, p1), 0.001f)))
        return;
    if (radius0 < 0.001f && radius1 < 0.001f)
        return;

    vec2 normal = vec2_skew(vec2_normalized(vec2_sub(p1, p0)));
    float vertices[8] =
    {
        p0.x + normal.x * radius0, p0.y + normal.y * radius0,
        p0.x - normal.x * radius0, p0.y - normal.y * radius0,
        p1.x - normal.x * radius1, p1.y - normal.y * radius1,
        p1.x + normal.x * radius1, p1.y + normal.y * radius1,
    };

    if (fillmode != fill_hollow)
        od_draw_polygon(r->od, vertices, 4, roundness, color);

    if (fillmode != fill_solid)
    {
        draw_color edge_color = (fillmode == fill_hollow) ? color : 0xff000000;
        float edge_radius = (fillmode == fill_hollow) ? thickness : RENDERER_OUTLINE_WIDTH;
        for (uint32_t i = 0; i < 4; ++i)
        {
            uint32_t next = (i + 1) % 4;
            od_draw_capsule(r->od, vertices[2 * i], vertices[2 * i + 1], vertices[2 * next], vertices[2 * next + 1], edge_radius, edge_color);
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_box(struct renderer* r, float x0, float y0, float x1, float y1, draw_color color)
{
    od_draw_box(r->od, x0, y0, x1, y1, 0.f, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_rounded_box(struct renderer* r, float x0, float y0, float x1, float y1, float radius, draw_color color)
{
    od_draw_box(r->od, x0, y0, x1, y1, radius, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_aabb(struct renderer* r, aabb box, draw_color color)
{
    renderer_draw_box(r, box.min.x, box.min.y, box.max.x, box.max.y, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_text(struct renderer* r, float x, float y, const char* text, draw_color color)
{
    od_draw_text(r->od, x, y, text, od_font_regular, RENDERER_FONT_SIZE, color);
}

//----------------------------------------------------------------------------------------------------------------------------
vec2 renderer_canvas_size(struct renderer* r)
{
    return (vec2) { (float)RENDERER_CANVAS_WIDTH, r->canvas_height };
}

//----------------------------------------------------------------------------------------------------------------------------
float renderer_text_width_view(struct renderer* r, const char* text, size_t length, enum od_font font, float size)
{
    return od_string_view_width(r->od, text, length, font, size);
}

//----------------------------------------------------------------------------------------------------------------------------
float renderer_text_line_height(struct renderer* r, enum od_font font, float size)
{
    return od_text_line_height(r->od, font, size);
}

//----------------------------------------------------------------------------------------------------------------------------
void renderer_draw_text_view(struct renderer* r, float x, float y, const char* text, size_t length, enum od_font font, float size, draw_color color)
{
    od_draw_string_view(r->od, x, y, text, length, font, size, color);
}
