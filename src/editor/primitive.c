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
    p->m_Width = width;
    p->m_Roundness = roundness;
    p->m_Thickness = 0.f;
    p->m_Shape = shape;
    p->m_Fillmode = fill_solid;
    p->m_Color = color;
    p->m_NameLength = 0;
    p->m_AABB = aabb_invalid();
    p->m_NumArcs = 0;
    p->m_Editmode = edit_nothing;
}

//----------------------------------------------------------------------------------------------------------------------------
bool primitive_test_mouse_cursor(struct primitive const* p, vec2 mouse_position, bool test_vertices)
{
    bool result = false;

    if (aabb_test_point(&p->m_AABB, mouse_position))
    {
        switch(p->m_Shape)
        {
        case shape_triangle: 
            {
                result = point_in_triangle(p->m_Points[0], p->m_Points[1], p->m_Points[2], mouse_position);
                break;
            }
        case shape_disc:
            {
                result = point_in_disc(p->m_Points[0], p->m_Roundness, mouse_position);
                break;
            }
        case shape_oriented_ellipse:
            {
                result = point_in_ellipse(p->m_Points[0], p->m_Points[1], p->m_Width, mouse_position);
                break;
            }
        case shape_oriented_box:
            {
                result = point_in_oriented_box(p->m_Points[0], p->m_Points[1], p->m_Width, mouse_position);
                break;
            }
        case shape_pie:
            {
                result = point_in_pie(p->m_Points[0], p->m_Direction, p->m_Radius, p->m_Aperture, mouse_position);
                break;
            }
        case shape_arc:
            {
                if (p->m_Radius>0.f)
                {
                    float half_thickness = p->m_Thickness * .5f;
                    result = !point_in_disc(p->m_Center, p->m_Radius - half_thickness , mouse_position);
                    result &= point_in_pie(p->m_Center, p->m_Direction, p->m_Radius + half_thickness, p->m_Aperture, mouse_position);
                }
                else
                    result = false;
                break;
            }
        case shape_spline : return true;
        case shape_trapezoid:
            {
                result = point_in_trapezoid(p->m_Points[0], p->m_Points[1], p->m_Width, p->m_Radius, mouse_position);
                break;
            }

        default: 
            return false;
        }
    }

    if (test_vertices)
    {
        for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
            result |= point_in_disc(p->m_Points[i], primitive_point_radius, mouse_position);
    }

    return result;
}


//----------------------------------------------------------------------------------------------------------------------------
float primitive_distance_to_nearest_point(struct primitive const* p, vec2 reference)
{
    float min_distance = FLT_MAX;
    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
    {
        float distance = vec2_sq_distance(p->m_Points[i], reference);
        if (distance < min_distance)
            min_distance = distance;
    }
    return min_distance;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_update_aabb(struct primitive* p)
{
    switch(p->m_Shape)
    {
    case shape_disc : p->m_AABB = aabb_from_circle(p->m_Points[0], p->m_Roundness);break;
    case shape_oriented_ellipse : p->m_AABB = aabb_from_obb(p->m_Points[0], p->m_Points[1], p->m_Width); break;
    case shape_triangle :
    {
        p->m_AABB = aabb_from_triangle(p->m_Points[0], p->m_Points[1], p->m_Points[2]);
        aabb_grow(&p->m_AABB, p->m_Fillmode == fill_hollow ? vec2_splat(p->m_Thickness * .5f) : vec2_splat(p->m_Roundness));
        break;
    }
    case shape_oriented_box :
        p->m_AABB = aabb_from_rounded_obb(p->m_Points[0], p->m_Points[1], p->m_Width,
                                         p->m_Roundness + (p->m_Fillmode == fill_hollow ? p->m_Thickness * .5f : 0.f));
        break;
    case shape_pie :
    {
        p->m_Direction = vec2_sub(p->m_Points[1], p->m_Points[0]);
        p->m_Radius = vec2_normalize(&p->m_Direction);
        p->m_AABB = aabb_from_pie(p->m_Points[0], p->m_Direction, p->m_Radius, p->m_Aperture);
        break;
    }
    case shape_arc :
    {
        arc_from_points(p->m_Points[0], p->m_Points[1], p->m_Points[2], &p->m_Center, &p->m_Direction, &p->m_Aperture, &p->m_Radius);
        p->m_AABB = aabb_from_arc(p->m_Center, p->m_Direction, p->m_Radius, p->m_Aperture);
        aabb_grow(&p->m_AABB, vec2_splat(p->m_Thickness * .5f));
        break;
    }
    case shape_spline :
    {
        p->m_NumArcs = biarc_spline(p->m_Points, primitive_get_num_points(p->m_Shape), p->m_Arcs);
        p->m_AABB = aabb_invalid();

        for(uint32_t i=0; i<p->m_NumArcs; ++i)
            p->m_AABB = aabb_merge(p->m_AABB, aabb_from_arc(p->m_Arcs[i].center, p->m_Arcs[i].direction, p->m_Arcs[i].radius, p->m_Arcs[i].aperture));

        aabb_grow(&p->m_AABB, vec2_splat(p->m_Thickness * .5f));
        break;
    }
    case shape_trapezoid :
    {
        p->m_AABB = aabb_from_trapezoid(p->m_Points[0], p->m_Points[1], p->m_Width, p->m_Radius);
        aabb_grow(&p->m_AABB, p->m_Fillmode == fill_hollow ? vec2_splat(p->m_Thickness * .5f) : vec2_splat(p->m_Roundness));
        break;
    }
    default: p->m_AABB = aabb_invalid();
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
    return sv_from_parts(p->m_Name, p->m_NameLength);
}

//-----------------------------------------------------------------------------------------------------------------------------
void primitive_assign_unique_name(struct primitive* p)
{
    String_View shape = primitive_shape_name(p->m_Shape);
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
            memcpy(p->m_Name, candidate.data, candidate.count);
            p->m_NameLength = (uint32_t)candidate.count;
            return;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
vec2 primitive_compute_center(struct primitive const* p)
{
    vec2 center = {.x = 0.f, .y = 0.f};
    uint32_t num_points = primitive_get_num_points(p->m_Shape);
    for(uint32_t i=0; i<num_points; ++i)
        center = vec2_add(center, p->m_Points[i]);

    return vec2_scale(center, 1.f / (float)num_points);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_deserialize(struct primitive* p, serializer_context* context, uint16_t major, uint16_t minor)
{
    p->m_NameLength = 0;
    if (major == 2)
    {
        if (minor == 0)
        {
            serializer_read_blob(context, p->m_Points, sizeof(vec2) * 3);
            p->m_Width = serializer_read_float(context);
            p->m_Aperture = serializer_read_float(context);
            p->m_Roundness = serializer_read_float(context);
            p->m_Thickness = serializer_read_float(context);
            serializer_read_struct(context, p->m_Shape);
            bool filled = serializer_read_uint8_t(context);
            p->m_Fillmode = filled ? fill_solid : fill_solid;
            uint32_t dummy;
            serializer_read_struct(context, dummy);
            serializer_read_struct(context, p->m_Color);
        }
        else if (minor >= 1)
        {
            if (minor<3)
            {
                serializer_read_blob(context, p->m_Points, sizeof(vec2) * 3);
                serializer_read_struct(context, p->m_Shape);
            }
            else
            {
                serializer_read_struct(context, p->m_Shape);
                serializer_read_blob(context, p->m_Points, sizeof(vec2) * primitive_get_num_points(p->m_Shape));
            }

            if (p->m_Shape == shape_oriented_ellipse || p->m_Shape == shape_oriented_box || p->m_Shape == shape_trapezoid)
                p->m_Width = serializer_read_float(context);
            if (p->m_Shape == shape_pie || p->m_Shape == shape_arc)
                p->m_Aperture = serializer_read_float(context);
            if (p->m_Shape != shape_pie && p->m_Shape != shape_arc)
                p->m_Roundness = serializer_read_float(context);
            if (p->m_Shape == shape_uneven_capsule || p->m_Shape == shape_trapezoid)
                p->m_Radius = serializer_read_float(context);

            p->m_Thickness = serializer_read_float(context);

            if (minor < 4)
            {
                bool filled = serializer_read_uint8_t(context);
                p->m_Fillmode = filled ? fill_solid : fill_solid;
                uint32_t dummy;
                serializer_read_struct(context, dummy);
                serializer_read_struct(context, p->m_Color);
            }
            else if (minor < 8)
            {
                serializer_read_struct(context, p->m_Fillmode);
                uint32_t dummy;
                serializer_read_struct(context, dummy);
                serializer_read_struct(context, p->m_Color);
            }
            else
            {
                serializer_read_struct(context, p->m_Fillmode);
                serializer_read_struct(context, p->m_Color);
            }
            if (minor < 10)
                p->m_Fillmode = ((uint32_t)p->m_Fillmode == 2u) ? fill_hollow : fill_solid;
            if (minor >= 9)
            {
                uint32_t length = serializer_read_uint32_t(context);
                if (length > PRIMITIVE_NAME_MAX)
                    length = PRIMITIVE_NAME_MAX;
                serializer_read_blob(context, p->m_Name, length);
                p->m_NameLength = length;
            }
            p->m_NumArcs = (p->m_Shape == shape_spline) ? 6 : 0;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_serialize(struct primitive const* p, serializer_context* context)
{
    serializer_write_struct(context, p->m_Shape);
    serializer_write_blob(context, p->m_Points, sizeof(vec2) * primitive_get_num_points(p->m_Shape));

    if (p->m_Shape == shape_oriented_ellipse || p->m_Shape == shape_oriented_box || p->m_Shape == shape_trapezoid)
        serializer_write_float(context, p->m_Width);
    if (p->m_Shape == shape_pie || p->m_Shape == shape_arc)
        serializer_write_float(context, p->m_Aperture);
    if (p->m_Shape != shape_pie && p->m_Shape != shape_arc)
        serializer_write_float(context, p->m_Roundness);
    if (p->m_Shape == shape_uneven_capsule || p->m_Shape == shape_trapezoid)
        serializer_write_float(context, p->m_Radius);

    serializer_write_float(context, p->m_Thickness);
    serializer_write_struct(context, p->m_Fillmode);
    serializer_write_struct(context, p->m_Color);
    serializer_write_uint32_t(context, p->m_NameLength);
    serializer_write_blob(context, p->m_Name, p->m_NameLength);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_translate(struct primitive* p, vec2 translation)
{
    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
        p->m_Points[i] = vec2_add(p->m_Points[i], translation);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_rotate(struct primitive* p, float angle)
{
    vec2 center = primitive_compute_center(p);
    vec2 rotation = vec2_angle(angle);

    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
    {
        p->m_Points[i] = vec2_sub(p->m_Points[i], center);
        p->m_Points[i] = vec2_rotate(p->m_Points[i], rotation);
        p->m_Points[i] = vec2_add(p->m_Points[i], center);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_scale(struct primitive* p, float scale)
{
    if (scale < 1.e-3f)
        return;

    vec2 center = primitive_compute_center(p);

    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
    {
        vec2 to_point = vec2_sub(p->m_Points[i], center);
        p->m_Points[i] = vec2_add(vec2_scale(to_point, scale), center);
    }

    p->m_Width *= scale;

    if (p->m_Shape == shape_disc)
        p->m_Roundness *= scale;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_normalize(struct primitive* p, const aabb* box)
{
    vec2 box_size = aabb_get_size(box);
    float normalization_factor = 1.f / float_min(box_size.x, box_size.y);

    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
        p->m_Points[i] = aabb_get_uv(box, p->m_Points[i]);

    for(uint32_t i=0; i<p->m_NumArcs; ++i)
    {
        p->m_Arcs[i].center = aabb_get_uv(box, p->m_Arcs[i].center);
        p->m_Arcs[i].radius *= normalization_factor; 
    }

    p->m_Center = aabb_get_uv(box, p->m_Center);
    p->m_Roundness *= normalization_factor;
    p->m_Thickness *= normalization_factor;
    p->m_Width *= normalization_factor;
    p->m_Radius *= normalization_factor;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_expand(struct primitive* p, const aabb* box)
{
    vec2 box_size = aabb_get_size(box);
    float expand_factor = float_min(box_size.x, box_size.y);

    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
        p->m_Points[i] = aabb_bilinear(box, p->m_Points[i]);

    for(uint32_t i=0; i<p->m_NumArcs; ++i)
    {
        p->m_Arcs[i].center = aabb_bilinear(box,  p->m_Arcs[i].center);
        p->m_Arcs[i].radius *= expand_factor; 
    }

    p->m_Center = aabb_bilinear(box, p->m_Center);
    p->m_Roundness *= expand_factor;
    p->m_Thickness *= expand_factor;
    p->m_Width *= expand_factor;
    p->m_Radius *= expand_factor;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw(struct primitive* p, struct renderer* gfx_context, float roundness, draw_color color)
{
    switch(p->m_Shape)
    {
    case shape_triangle:
    {
        renderer_draw_triangle(gfx_context, p->m_Points[0], p->m_Points[1], p->m_Points[2], roundness, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_disc:
    {
        renderer_draw_disc(gfx_context, p->m_Points[0], p->m_Roundness, p-> m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_oriented_ellipse:
    {
        renderer_draw_ellipse(gfx_context, p->m_Points[0], p->m_Points[1], p->m_Width, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_oriented_box:
    {
        renderer_draw_orientedbox(gfx_context, p->m_Points[0], p->m_Points[1], p->m_Width, roundness, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_pie:
    {
        renderer_draw_pie(gfx_context, p->m_Points[0], p->m_Points[1], p->m_Aperture, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_arc:
    {
        renderer_draw_arc(gfx_context, p->m_Center, p->m_Direction, p->m_Aperture, p->m_Radius, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    case shape_spline:
    {
        for(uint32_t i=0; i<p->m_NumArcs; ++i)
        {
            if (p->m_Arcs[i].radius > 0.f)
                renderer_draw_arc(gfx_context, p->m_Arcs[i].center, p->m_Arcs[i].direction, p->m_Arcs[i].aperture, p->m_Arcs[i].radius, p->m_Thickness, p->m_Fillmode, color);
            else
                renderer_draw_line(gfx_context, p->m_Arcs[i].center, p->m_Arcs[i].direction, p->m_Thickness, color);
        }
        break;
    }

    case shape_trapezoid:
    {
        renderer_draw_trapezoid(gfx_context, p->m_Points[0], p->m_Points[1], p->m_Width, p->m_Radius, roundness, p->m_Thickness, p->m_Fillmode, color);
        break;
    }

    default: 
        break;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw_aabb(struct primitive* p, struct renderer* gfx_context, draw_color color)
{
    renderer_draw_aabb(gfx_context, p->m_AABB, color);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_draw_selected(struct primitive* p, struct renderer* gfx_context, draw_color color)
{
    renderer_begin_combination(gfx_context, 1.f, false);
    primitive_draw(p, gfx_context, p->m_Roundness, color);
    renderer_end_combination(gfx_context);

    for(uint32_t i=0; i<primitive_get_num_points(p->m_Shape); ++i)
        renderer_draw_disc(gfx_context, p->m_Points[i], primitive_point_radius, -1.f, fill_solid, point_color);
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

