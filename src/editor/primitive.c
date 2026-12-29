#define SV_IMPLEMENTATION
#include "primitive.h"
#include "primitive_list.h"
#include <stdio.h>
#include <string.h>
#include "../system/point_in.h"
#include "../system/arc.h"
#include "../system/palettes.h"
#include "../system/serializer.h"
#include "../system/log.h"
#include "../renderer/renderer.h"
#include "../system/biarc.h"

static draw_color point_color = 0x7f10e010u;

#define UNUSED_VARIABLE(a) (void)(a)

//----------------------------------------------------------------------------------------------------------------------------
void primitive_init(struct primitive* p, enum primitive_shape shape, color4f color, float roundness, float width)
{
    p->width = width;
    p->roundness = roundness;
    p->thickness = 0.f;
    p->shape = shape;
    p->fill_mode = fill_solid;
    p->color = color;
    p->name_length = 0;
    p->aabb = aabb_invalid();
    p->num_arcs = 0;
    p->edit_mode = edit_nothing;
}

//----------------------------------------------------------------------------------------------------------------------------
bool primitive_test_mouse_cursor(struct primitive const* p, vec2 mouse_position, bool test_vertices)
{
    bool result = false;

    if (aabb_test_point(&p->aabb, mouse_position))
    {
        switch(p->shape)
        {
        case shape_triangle: 
            {
                result = point_in_triangle(p->points[0], p->points[1], p->points[2], mouse_position);
                break;
            }
        case shape_disc:
            {
                result = point_in_disc(p->points[0], p->roundness, mouse_position);
                break;
            }
        case shape_oriented_ellipse:
            {
                result = point_in_ellipse(p->points[0], p->points[1], p->width, mouse_position);
                break;
            }
        case shape_oriented_box:
            {
                result = point_in_oriented_box(p->points[0], p->points[1], p->width, mouse_position);
                break;
            }
        case shape_pie:
            {
                result = point_in_pie(p->points[0], p->direction, p->radius, p->aperture, mouse_position);
                break;
            }
        case shape_arc:
            {
                if (p->radius>0.f)
                {
                    float half_thickness = p->thickness * .5f;
                    result = !point_in_disc(p->center, p->radius - half_thickness , mouse_position);
                    result &= point_in_pie(p->center, p->direction, p->radius + half_thickness, p->aperture, mouse_position);
                }
                else
                    result = false;
                break;
            }
        case shape_spline : return true;
        case shape_trapezoid:
            {
                result = point_in_trapezoid(p->points[0], p->points[1], p->width, p->radius, mouse_position);
                break;
            }

        default: 
            return false;
        }
    }

    if (test_vertices)
    {
        for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
            result |= point_in_disc(p->points[i], primitive_point_radius, mouse_position);
    }

    return result;
}


//----------------------------------------------------------------------------------------------------------------------------
float primitive_distance_to_nearest_point(struct primitive const* p, vec2 reference)
{
    float min_distance = FLT_MAX;
    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
    {
        float distance = vec2_sq_distance(p->points[i], reference);
        if (distance < min_distance)
            min_distance = distance;
    }
    return min_distance;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_update_aabb(struct primitive* p)
{
    switch(p->shape)
    {
    case shape_disc : p->aabb = aabb_from_circle(p->points[0], p->roundness);break;
    case shape_oriented_ellipse : p->aabb = aabb_from_obb(p->points[0], p->points[1], p->width); break;
    case shape_triangle :
    {
        p->aabb = aabb_from_triangle(p->points[0], p->points[1], p->points[2]);
        aabb_grow(&p->aabb, p->fill_mode == fill_hollow ? vec2_splat(p->thickness * .5f) : vec2_splat(p->roundness));
        break;
    }
    case shape_oriented_box :
        p->aabb = aabb_from_rounded_obb(p->points[0], p->points[1], p->width,
                                         p->roundness + (p->fill_mode == fill_hollow ? p->thickness * .5f : 0.f));
        break;
    case shape_pie :
    {
        p->direction = vec2_sub(p->points[1], p->points[0]);
        p->radius = vec2_normalize(&p->direction);
        p->aabb = aabb_from_pie(p->points[0], p->direction, p->radius, p->aperture);
        break;
    }
    case shape_arc :
    {
        arc_from_points(p->points[0], p->points[1], p->points[2], &p->center, &p->direction, &p->aperture, &p->radius);
        p->aabb = aabb_from_arc(p->center, p->direction, p->radius, p->aperture);
        aabb_grow(&p->aabb, vec2_splat(p->thickness * .5f));
        break;
    }
    case shape_spline :
    {
        p->num_arcs = biarc_spline(p->points, primitive_get_num_points(p->shape), p->arcs);
        p->aabb = aabb_invalid();

        for(uint32_t i=0; i<p->num_arcs; ++i)
            p->aabb = aabb_merge(p->aabb, aabb_from_arc(p->arcs[i].center, p->arcs[i].direction, p->arcs[i].radius, p->arcs[i].aperture));

        aabb_grow(&p->aabb, vec2_splat(p->thickness * .5f));
        break;
    }
    case shape_trapezoid :
    {
        p->aabb = aabb_from_trapezoid(p->points[0], p->points[1], p->width, p->radius);
        aabb_grow(&p->aabb, p->fill_mode == fill_hollow ? vec2_splat(p->thickness * .5f) : vec2_splat(p->roundness));
        break;
    }
    default: p->aabb = aabb_invalid();
    }
}

//----------------------------------------------------------------------------------------------------------------------------
String_View primitive_shape_name(enum primitive_shape shape)
{
    switch(shape)
    {
    case shape_disc: return SV("disc");
    case shape_oriented_box: return SV("box");
    case shape_oriented_ellipse: return SV("ellipse");
    case shape_pie: return SV("pie");
    case shape_arc: return SV("arc");
    case shape_triangle: return SV("triangle");
    case shape_spline: return SV("spline");
    case shape_trapezoid: return SV("trapezoid");
    default: return SV("unknown");
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
String_View primitive_name(struct primitive const* p)
{
    return sv_from_parts(p->name, p->name_length);
}

//-----------------------------------------------------------------------------------------------------------------------------
void primitive_assign_unique_name(struct primitive* p)
{
    String_View shape = primitive_shape_name(p->shape);
    for (uint32_t suffix = 0;; ++suffix)
    {
        char buffer[PRIMITIVE_NAME_MAX];
        int32_t length = snprintf(buffer, sizeof(buffer), "%.*s_%u", (int)shape.count, shape.data, suffix);
        if (length < 0)
            length = 0;
        if ((size_t)length >= sizeof(buffer))
            length = (int32_t)sizeof(buffer) - 1;
        String_View candidate = sv_from_parts(buffer, (size_t)length);
        bool taken = false;
        for (uint32_t i = 0; i < plist_size(); ++i)
        {
            if (sv_eq(primitive_name(plist_get(i)), candidate))
            {
                taken = true;
                break;
            }
        }
        if (!taken)
        {
            memcpy(p->name, candidate.data, candidate.count);
            p->name_length = (uint32_t)candidate.count;
            return;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
vec2 primitive_compute_center(struct primitive const* p)
{
    vec2 center = {.x = 0.f, .y = 0.f};
    uint32_t num_points = primitive_get_num_points(p->shape);
    for(uint32_t i=0; i<num_points; ++i)
        center = vec2_add(center, p->points[i]);

    return vec2_scale(center, 1.f / (float)num_points);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_deserialize(struct primitive* p, serializer_context* context, uint16_t major, uint16_t minor)
{
    p->name_length = 0;
    if (major == 2)
    {
        if (minor == 0)
        {
            serializer_read_blob(context, p->points, sizeof(vec2) * 3);
            p->width = serializer_read_float(context);
            p->aperture = serializer_read_float(context);
            p->roundness = serializer_read_float(context);
            p->thickness = serializer_read_float(context);
            serializer_read_struct(context, p->shape);
            bool filled = serializer_read_uint8_t(context);
            p->fill_mode = filled ? fill_solid : fill_solid;
            uint32_t dummy;
            serializer_read_struct(context, dummy);
            serializer_read_struct(context, p->color);
        }
        else if (minor >= 1)
        {
            if (minor<3)
            {
                serializer_read_blob(context, p->points, sizeof(vec2) * 3);
                serializer_read_struct(context, p->shape);
            }
            else
            {
                serializer_read_struct(context, p->shape);
                serializer_read_blob(context, p->points, sizeof(vec2) * primitive_get_num_points(p->shape));
            }

            if (p->shape == shape_oriented_ellipse || p->shape == shape_oriented_box || p->shape == shape_trapezoid)
                p->width = serializer_read_float(context);
            if (p->shape == shape_pie || p->shape == shape_arc)
                p->aperture = serializer_read_float(context);
            if (p->shape != shape_pie && p->shape != shape_arc)
                p->roundness = serializer_read_float(context);
            if (p->shape == shape_uneven_capsule || p->shape == shape_trapezoid)
                p->radius = serializer_read_float(context);

            p->thickness = serializer_read_float(context);

            if (minor < 4)
            {
                bool filled = serializer_read_uint8_t(context);
                p->fill_mode = filled ? fill_solid : fill_solid;
                uint32_t dummy;
                serializer_read_struct(context, dummy);
                serializer_read_struct(context, p->color);
            }
            else if (minor < 8)
            {
                serializer_read_struct(context, p->fill_mode);
                uint32_t dummy;
                serializer_read_struct(context, dummy);
                serializer_read_struct(context, p->color);
            }
            else
            {
                serializer_read_struct(context, p->fill_mode);
                serializer_read_struct(context, p->color);
            }
            if (minor < 10)
                p->fill_mode = ((uint32_t)p->fill_mode == 2u) ? fill_hollow : fill_solid;
            if (minor >= 9)
            {
                uint32_t length = serializer_read_uint32_t(context);
                if (length > PRIMITIVE_NAME_MAX)
                    length = PRIMITIVE_NAME_MAX;
                serializer_read_blob(context, p->name, length);
                p->name_length = length;
            }
            p->num_arcs = (p->shape == shape_spline) ? 6 : 0;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_serialize(struct primitive const* p, serializer_context* context)
{
    serializer_write_struct(context, p->shape);
    serializer_write_blob(context, p->points, sizeof(vec2) * primitive_get_num_points(p->shape));

    if (p->shape == shape_oriented_ellipse || p->shape == shape_oriented_box || p->shape == shape_trapezoid)
        serializer_write_float(context, p->width);
    if (p->shape == shape_pie || p->shape == shape_arc)
        serializer_write_float(context, p->aperture);
    if (p->shape != shape_pie && p->shape != shape_arc)
        serializer_write_float(context, p->roundness);
    if (p->shape == shape_uneven_capsule || p->shape == shape_trapezoid)
        serializer_write_float(context, p->radius);

    serializer_write_float(context, p->thickness);
    serializer_write_struct(context, p->fill_mode);
    serializer_write_struct(context, p->color);
    serializer_write_uint32_t(context, p->name_length);
    serializer_write_blob(context, p->name, p->name_length);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_translate(struct primitive* p, vec2 translation)
{
    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
        p->points[i] = vec2_add(p->points[i], translation);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_rotate(struct primitive* p, float angle)
{
    vec2 center = primitive_compute_center(p);
    vec2 rotation = vec2_angle(angle);

    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
    {
        p->points[i] = vec2_sub(p->points[i], center);
        p->points[i] = vec2_rotate(p->points[i], rotation);
        p->points[i] = vec2_add(p->points[i], center);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_scale(struct primitive* p, float scale)
{
    if (scale < 1.e-3f)
        return;

    vec2 center = primitive_compute_center(p);

    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
    {
        vec2 to_point = vec2_sub(p->points[i], center);
        p->points[i] = vec2_add(vec2_scale(to_point, scale), center);
    }

    p->width *= scale;

    if (p->shape == shape_disc)
        p->roundness *= scale;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_normalize(struct primitive* p, const aabb* box)
{
    vec2 box_size = aabb_get_size(box);
    float normalization_factor = 1.f / float_min(box_size.x, box_size.y);

    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
        p->points[i] = aabb_get_uv(box, p->points[i]);

    for(uint32_t i=0; i<p->num_arcs; ++i)
    {
        p->arcs[i].center = aabb_get_uv(box, p->arcs[i].center);
        p->arcs[i].radius *= normalization_factor;
    }

    p->center = aabb_get_uv(box, p->center);
    p->roundness *= normalization_factor;
    p->thickness *= normalization_factor;
    p->width *= normalization_factor;
    p->radius *= normalization_factor;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_expand(struct primitive* p, const aabb* box)
{
    vec2 box_size = aabb_get_size(box);
    float expand_factor = float_min(box_size.x, box_size.y);

    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
        p->points[i] = aabb_bilinear(box, p->points[i]);

    for(uint32_t i=0; i<p->num_arcs; ++i)
    {
        p->arcs[i].center = aabb_bilinear(box,  p->arcs[i].center);
        p->arcs[i].radius *= expand_factor;
    }

    p->center = aabb_bilinear(box, p->center);
    p->roundness *= expand_factor;
    p->thickness *= expand_factor;
    p->width *= expand_factor;
    p->radius *= expand_factor;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw(struct primitive* p, struct renderer* gfx_context, float roundness, draw_color color)
{
    switch(p->shape)
    {
    case shape_triangle:
    {
        renderer_draw_triangle(gfx_context, p->points[0], p->points[1], p->points[2], roundness, p->thickness, p->fill_mode, color);
        break;
    }

    case shape_disc:
    {
        renderer_draw_disc(gfx_context, p->points[0], p->roundness, p-> thickness, p->fill_mode, color);
        break;
    }

    case shape_oriented_ellipse:
    {
        renderer_draw_ellipse(gfx_context, p->points[0], p->points[1], p->width, p->thickness, p->fill_mode, color);
        break;
    }

    case shape_oriented_box:
    {
        renderer_draw_orientedbox(gfx_context, p->points[0], p->points[1], p->width, roundness, p->thickness, p->fill_mode, color);
        break;
    }

    case shape_pie:
    {
        renderer_draw_pie(gfx_context, p->points[0], p->points[1], p->aperture, p->thickness, p->fill_mode, color);
        break;
    }

    case shape_arc:
    {
        renderer_draw_arc(gfx_context, p->center, p->direction, p->aperture, p->radius, p->thickness, p->fill_mode, color);
        break;
    }

    case shape_spline:
    {
        for(uint32_t i=0; i<p->num_arcs; ++i)
        {
            if (p->arcs[i].radius > 0.f)
                renderer_draw_arc(gfx_context, p->arcs[i].center, p->arcs[i].direction, p->arcs[i].aperture,
                                  p->arcs[i].radius, p->thickness, p->fill_mode, color);
            else
                renderer_draw_line(gfx_context, p->arcs[i].center, p->arcs[i].direction, p->thickness, color);
        }
        break;
    }

    case shape_trapezoid:
    {
        renderer_draw_trapezoid(gfx_context, p->points[0], p->points[1], p->width, p->radius, roundness, p->thickness, p->fill_mode, color);
        break;
    }

    default: 
        break;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw_aabb(struct primitive* p, struct renderer* gfx_context, draw_color color)
{
    renderer_draw_aabb(gfx_context, p->aabb, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw_selected(struct primitive* p, struct renderer* gfx_context, draw_color color)
{
    renderer_begin_combination(gfx_context, 1.f, false);
    primitive_draw(p, gfx_context, p->roundness, color);
    renderer_end_combination(gfx_context);

    for(uint32_t i=0; i<primitive_get_num_points(p->shape); ++i)
        renderer_draw_disc(gfx_context, p->points[i], primitive_point_radius, -1.f, fill_solid, point_color);
}


//-----------------------------------------------------------------------------------------------------------------------------
void primitive_draw_spline(struct renderer* gfx_context, const vec2* points, uint32_t num_points, float thickness, draw_color color)
{
    struct arc arcs[primitive_max_arcs];
    uint32_t num_arcs;
    num_arcs = biarc_spline(points, num_points, arcs);

    renderer_begin_combination(gfx_context, 1.f, false);
    for(uint32_t i=0; i<num_arcs; ++i)
        if (arcs[i].radius>0.f)
            renderer_draw_arc(gfx_context, arcs[i].center, arcs[i].direction, arcs[i].aperture, arcs[i].radius, thickness, fill_solid, color);
        else
            renderer_draw_line(gfx_context, arcs[i].center, arcs[i].direction, thickness, color);

    renderer_end_combination(gfx_context);
}

