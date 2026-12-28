#include "../third_party/greatest.h"
#include <string.h>
#include "../src/editor/export.h"
#include "../src/editor/primitive.h"
#include "../src/system/format.h"

static void export_primitive_to(char* out, size_t capacity, struct primitive* p, uint32_t index, float smooth_value)
{
    struct string_buffer b = string_buffer_init(capacity);
    shadertoy_export_primitive(&b, p, index, smooth_value);
    size_t written = (size_t)(b.current - b.buffer);
    if (written >= capacity)
        written = capacity - 1;
    memcpy(out, b.buffer, written);
    out[written] = '\0';
    string_buffer_terminate(&b);
}

TEST shadertoy_start_copies_boilerplate(void)
{
    struct string_buffer b = string_buffer_init(1 << 20);
    shadertoy_start(&b);
    ASSERT(b.current > b.buffer + 1000);
    ASSERT(strncmp(b.buffer, "// This shader has been automatically generated from ToodeeSculpt", 62) == 0);
    string_buffer_terminate(&b);
    PASS();
}

TEST shadertoy_export_disc(void)
{
    struct primitive p;
    primitive_init(&p, shape_disc, (color4f) {1.f, 0.f, 0.f, 1.f}, 0.2f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.5f, 0.5f});
    char out[4096];
    export_primitive_to(out, sizeof(out), &p, 0, 0.01f);
    ASSERT(strstr(out, "sd_disc(p, vec2(0.500000, 0.500000), 0.200000);") != NULL);
    ASSERT(strstr(out, "smooth_minimum(d0, d, 0.010000);") != NULL);
    PASS();
}

TEST shadertoy_export_hollow_uses_abs(void)
{
    struct primitive p;
    primitive_init(&p, shape_disc, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.2f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    p.m_Fillmode = fill_hollow;
    char out[4096];
    export_primitive_to(out, sizeof(out), &p, 2, 0.01f);
    ASSERT(strstr(out, "d2 = abs(d);") != NULL);
    PASS();
}

TEST shadertoy_export_box_and_triangle_subtract_roundness(void)
{
    struct primitive box;
    primitive_init(&box, shape_oriented_box, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.1f, 0.3f);
    primitive_set_points(&box, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&box, 1, (vec2) {1.f, 0.f});
    char out[4096];
    export_primitive_to(out, sizeof(out), &box, 0, 0.01f);
    ASSERT(strstr(out, "sd_oriented_box(p, vec2(0.000000, 0.000000), vec2(1.000000, 0.000000), 0.300000);") != NULL);
    ASSERT(strstr(out, "d0 -= 0.100000;") != NULL);
    struct primitive triangle;
    primitive_init(&triangle, shape_triangle, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.1f, 0.f);
    primitive_set_points(&triangle, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&triangle, 1, (vec2) {1.f, 0.f});
    primitive_set_points(&triangle, 2, (vec2) {0.f, 1.f});
    export_primitive_to(out, sizeof(out), &triangle, 1, 0.01f);
    ASSERT(strstr(out, "sd_triangle(p, vec2(0.000000, 0.000000), vec2(1.000000, 0.000000), vec2(0.000000, 1.000000));") != NULL);
    PASS();
}

TEST shadertoy_export_ellipse_pie_and_arc(void)
{
    struct primitive ellipse;
    primitive_init(&ellipse, shape_oriented_ellipse, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.f, 0.4f);
    primitive_set_points(&ellipse, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&ellipse, 1, (vec2) {1.f, 0.f});
    char out[4096];
    export_primitive_to(out, sizeof(out), &ellipse, 0, 0.01f);
    ASSERT(strstr(out, "sd_oriented_ellipse(p, vec2(0.000000, 0.000000), vec2(1.000000, 0.000000), 0.400000);") != NULL);
    struct primitive pie;
    primitive_init(&pie, shape_pie, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.f, 0.f);
    primitive_set_points(&pie, 0, (vec2) {0.f, 0.f});
    pie.m_Direction = (vec2) {1.f, 0.f};
    pie.m_Radius = 0.5f;
    pie.m_Aperture = VEC2_PI_2;
    export_primitive_to(out, sizeof(out), &pie, 1, 0.01f);
    ASSERT(strstr(out, "sd_oriented_pie(p, vec2(0.000000, 0.000000), vec2(1.000000, 0.000000)") != NULL);
    struct primitive arc;
    primitive_init(&arc, shape_arc, (color4f) {1.f, 1.f, 1.f, 1.f}, 0.f, 0.f);
    arc.m_Center = (vec2) {0.f, 0.f};
    arc.m_Direction = (vec2) {1.f, 0.f};
    arc.m_Aperture = VEC2_PI_4;
    arc.m_Radius = 0.5f;
    arc.m_Thickness = 0.1f;
    export_primitive_to(out, sizeof(out), &arc, 2, 0.01f);
    ASSERT(strstr(out, "sd_oriented_ring(p, vec2(0.000000, 0.000000), vec2(1.000000, 0.000000)") != NULL);
    PASS();
}

TEST shadertoy_export_spline_expands_arcs(void)
{
    struct primitive spline;
    primitive_init(&spline, shape_spline, (color4f) {1.f, 0.f, 0.f, 1.f}, 0.f, 0.f);
    spline.m_Thickness = 0.1f;
    spline.m_NumArcs = 1;
    spline.m_Arcs[0].center = (vec2) {0.f, 0.f};
    spline.m_Arcs[0].direction = (vec2) {1.f, 0.f};
    spline.m_Arcs[0].aperture = VEC2_PI_4;
    spline.m_Arcs[0].radius = 0.5f;
    char out[4096];
    export_primitive_to(out, sizeof(out), &spline, 3, 0.01f);
    ASSERT(strstr(out, "float d3_0 = ") != NULL);
    ASSERT(strstr(out, "sd_oriented_ring(p, vec2(0.000000, 0.000000)") != NULL);
    PASS();
}

TEST shadertoy_finalize_writes_main_image(void)
{
    struct string_buffer b = string_buffer_init(4096);
    shadertoy_finalize(&b);
    char out[4096];
    size_t written = (size_t)(b.current - b.buffer);
    if (written >= sizeof(out))
        written = sizeof(out) - 1;
    memcpy(out, b.buffer, written);
    out[written] = '\0';
    ASSERT(strstr(out, "return vec4(color, d);") != NULL);
    ASSERT(strstr(out, "void mainImage") != NULL);
    string_buffer_terminate(&b);
    PASS();
}

SUITE(export_suite)
{
    RUN_TEST(shadertoy_start_copies_boilerplate);
    RUN_TEST(shadertoy_export_disc);
    RUN_TEST(shadertoy_export_hollow_uses_abs);
    RUN_TEST(shadertoy_export_box_and_triangle_subtract_roundness);
    RUN_TEST(shadertoy_export_ellipse_pie_and_arc);
    RUN_TEST(shadertoy_export_spline_expands_arcs);
    RUN_TEST(shadertoy_finalize_writes_main_image);
}
