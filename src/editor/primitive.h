#ifndef __PRIMITIVE_BASE__H__
#define __PRIMITIVE_BASE__H__

#include <assert.h>
#ifdef __cplusplus
#define SVDEF extern "C"
#endif
#include "../../third_party/sv.h"
#include "../system/aabb.h"
#include "../system/color.h"
#include "../renderer/renderer.h"
#include "../system/serializer.h"
#include "../system/palettes.h"
#include "../system/biarc.h"

#define INVALID_INDEX (0xffffffffu)

enum {PRIMITIVE_MAXPOINTS = 4};

#define PRIMITIVE_NAME_MAX (32)
#define primitive_point_radius (6.f)
#define primitive_max_thickness (100.f)
#define primitive_colinear_threshold (0.2f)
#define primitive_max_arcs ((PRIMITIVE_MAXPOINTS-1)*2)

// almost in sync with primitive_type to not invalid old files
enum primitive_shape
{
    shape_invalid = INVALID_INDEX,
    shape_oriented_box = 2,
    shape_disc = 3,
    shape_oriented_ellipse = 5,
    shape_triangle = 4,
    shape_pie = 6,
    shape_arc = 7,
    shape_spline,
    shape_uneven_capsule,
    shape_trapezoid
};

enum primitive_edition
{
    edit_nothing,
    edit_radius,
    edit_roundness,
    edit_width
};

struct primitive
{
    struct arc m_Arcs[primitive_max_arcs];
    aabb m_AABB;
    vec2 m_Points[PRIMITIVE_MAXPOINTS];
    vec2 m_Direction;
    vec2 m_Center;
    float m_Width; 
    float m_Aperture;
    float m_Roundness;
    float m_Thickness;
    float m_Radius;
    enum primitive_shape m_Shape;
    uint32_t m_NumArcs;
    enum primitive_fillmode m_Fillmode;
    color4f m_Color;
    // name bytes, not null terminated; use primitive_name() for a String_View over them
    char m_Name[PRIMITIVE_NAME_MAX];
    uint32_t m_NameLength;

    // edit variable
    enum primitive_edition m_Editmode;
};

extern struct palette primitive_palette;

#ifdef __cplusplus
extern "C" {
#endif

struct renderer;

void primitive_init(struct primitive* p, enum primitive_shape type, color4f color, float roundness, float width);
bool primitive_test_mouse_cursor(struct primitive const* primitive, vec2 mouse_position, bool test_vertices);
float primitive_distance_to_nearest_point(struct primitive const* primitive, vec2 reference);
void primitive_update_aabb(struct primitive* primitive);
String_View primitive_shape_name(enum primitive_shape shape);
String_View primitive_name(struct primitive const* primitive);
void primitive_assign_unique_name(struct primitive* primitive);
vec2 primitive_compute_center(struct primitive const* primitive);
void primitive_deserialize(struct primitive* primitive, serializer_context* context, uint16_t major, uint16_t minor);
void primitive_serialize(struct primitive const* primitive, serializer_context* context);
void primitive_translate(struct primitive* p, vec2 translation);
void primitive_rotate(struct primitive* p, float angle);
void primitive_scale(struct primitive* p, float scale);
void primitive_normalize(struct primitive* p, const aabb* box);
void primitive_expand(struct primitive* p, const aabb* box);
void primitive_draw(struct primitive* p, struct renderer* gfx_context, float roundness, draw_color color);
void primitive_draw_selected(struct primitive* p, struct renderer* gfx_context, draw_color color);
void primitive_draw_aabb(struct primitive* p, struct renderer* gfx_context, draw_color color);
void primitive_draw_spline(struct renderer* gfx_context, const vec2* points, uint32_t num_points, float thickness, draw_color color);

#ifdef __cplusplus
}
#endif

//----------------------------------------------------------------------------------------------------------------------------
static inline uint32_t primitive_get_num_points(enum primitive_shape shape)
{
    switch(shape)
    {
    case shape_disc: return 1;
    case shape_oriented_ellipse:
    case shape_pie:
    case shape_uneven_capsule:
    case shape_trapezoid:
    case shape_oriented_box: return 2;
    case shape_arc:
    case shape_triangle: return 3;
    case shape_spline: return 4;
    default: return 0;
    }
}

//----------------------------------------------------------------------------------------------------------------------------
static inline void primitive_set_points(struct primitive* p, uint32_t index, vec2 point) 
{
    assert(index < primitive_get_num_points(p->m_Shape)); 
    p->m_Points[index] = point;
}

//----------------------------------------------------------------------------------------------------------------------------
static inline vec2 primitive_get_points(struct primitive* p, uint32_t index) 
{
    assert(index < primitive_get_num_points(p->m_Shape)); 
    return p->m_Points[index];
}

//----------------------------------------------------------------------------------------------------------------------------
static inline void primitive_set_invalid(struct primitive* p)
{
    p->m_Shape = shape_invalid;
    p->m_NameLength = 0;
}

//----------------------------------------------------------------------------------------------------------------------------
static inline bool primitive_is_valid(struct primitive* p)
{
    return p->m_Shape != shape_invalid;
}

#endif
