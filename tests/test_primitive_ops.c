#include "../third_party/greatest.h"
#include <math.h>
#include "../src/editor/primitive.h"

static const color4f test_color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };

TEST primitive_init_defaults(void)
{
    struct primitive p;
    primitive_init(&p, shape_disc, test_color, 7.f, 3.f);
    ASSERT(p.m_Shape == shape_disc);
    ASSERT(p.m_Width == 3.f);
    ASSERT(p.m_Roundness == 7.f);
    ASSERT(p.m_Thickness == 0.f);
    ASSERT(p.m_Fillmode == fill_solid);
    ASSERT(p.m_NameLength == 0);
    ASSERT(p.m_NumArcs == 0);
    ASSERT(p.m_Editmode == edit_nothing);
    ASSERT(!aabb_is_valid(p.m_AABB));
    ASSERT(primitive_is_valid(&p));
    PASS();
}

TEST primitive_translate_and_center(void)
{
    struct primitive p;
    primitive_init(&p, shape_triangle, test_color, 0.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_set_points(&p, 2, (vec2) {0.f, 10.f});
    vec2 center = primitive_compute_center(&p);
    ASSERT_IN_RANGE(10.f / 3.f, center.x, 1e-5f);
    ASSERT_IN_RANGE(10.f / 3.f, center.y, 1e-5f);
    primitive_translate(&p, (vec2) {1.f, -2.f});
    ASSERT(vec2_equal(primitive_get_points(&p, 0), (vec2) {1.f, -2.f}));
    ASSERT(vec2_equal(primitive_get_points(&p, 1), (vec2) {11.f, -2.f}));
    ASSERT(vec2_equal(primitive_get_points(&p, 2), (vec2) {1.f, 8.f}));
    PASS();
}

TEST primitive_rotate_quarter_turn(void)
{
    struct primitive p;
    primitive_init(&p, shape_triangle, test_color, 0.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_set_points(&p, 2, (vec2) {0.f, 10.f});
    primitive_rotate(&p, VEC2_PI_2);
    vec2 first = primitive_get_points(&p, 0);
    ASSERT_IN_RANGE(20.f / 3.f, first.x, 1e-4f);
    ASSERT_IN_RANGE(0.f, first.y, 1e-4f);
    PASS();
}

TEST primitive_scale_grows_about_center(void)
{
    struct primitive p;
    primitive_init(&p, shape_oriented_box, test_color, 0.f, 4.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_scale(&p, 2.f);
    ASSERT(vec2_equal(primitive_get_points(&p, 0), (vec2) {-5.f, 0.f}));
    ASSERT(vec2_equal(primitive_get_points(&p, 1), (vec2) {15.f, 0.f}));
    ASSERT(p.m_Width == 8.f);
    struct primitive disc;
    primitive_init(&disc, shape_disc, test_color, 5.f, 0.f);
    primitive_set_points(&disc, 0, (vec2) {10.f, 0.f});
    primitive_scale(&disc, 2.f);
    ASSERT(disc.m_Roundness == 10.f);
    primitive_scale(&disc, 0.0001f);
    ASSERT(disc.m_Roundness == 10.f);
    ASSERT(vec2_equal(primitive_get_points(&disc, 0), (vec2) {10.f, 0.f}));
    PASS();
}

TEST primitive_distance_to_nearest_point_is_squared(void)
{
    struct primitive p;
    primitive_init(&p, shape_disc, test_color, 5.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    ASSERT_IN_RANGE(25.f, primitive_distance_to_nearest_point(&p, (vec2) {3.f, 4.f}), 1e-6f);
    PASS();
}

TEST primitive_update_aabb_disc_and_pie(void)
{
    struct primitive disc;
    primitive_init(&disc, shape_disc, test_color, 5.f, 0.f);
    primitive_set_points(&disc, 0, (vec2) {10.f, 10.f});
    primitive_update_aabb(&disc);
    ASSERT(vec2_equal(disc.m_AABB.min, (vec2) {5.f, 5.f}));
    ASSERT(vec2_equal(disc.m_AABB.max, (vec2) {15.f, 15.f}));
    struct primitive pie;
    primitive_init(&pie, shape_pie, test_color, 0.f, 0.f);
    primitive_set_points(&pie, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&pie, 1, (vec2) {10.f, 0.f});
    pie.m_Aperture = VEC2_PI_2;
    primitive_update_aabb(&pie);
    ASSERT_IN_RANGE(10.f, pie.m_Radius, 1e-5f);
    ASSERT(vec2_equal(pie.m_Direction, (vec2) {1.f, 0.f}));
    ASSERT_IN_RANGE(0.f, pie.m_AABB.min.x, 1e-4f);
    ASSERT_IN_RANGE(-10.f, pie.m_AABB.min.y, 1e-4f);
    ASSERT_IN_RANGE(10.f, pie.m_AABB.max.x, 1e-4f);
    ASSERT_IN_RANGE(10.f, pie.m_AABB.max.y, 1e-4f);
    PASS();
}

//----------------------------------------------------------------------------------------------------------------------------
TEST primitive_update_aabb_oriented_box_hollow(void)
{
    struct primitive p;
    primitive_init(&p, shape_oriented_box, test_color, 2.f, 4.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    p.m_Fillmode = fill_hollow;
    p.m_Thickness = 2.f;
    primitive_update_aabb(&p);
    ASSERT(vec2_equal(p.m_AABB.min, (vec2) {-3.f, -5.f}));
    ASSERT(vec2_equal(p.m_AABB.max, (vec2) {13.f, 5.f}));

    p.m_Fillmode = fill_solid;
    primitive_update_aabb(&p);
    ASSERT(vec2_equal(p.m_AABB.min, (vec2) {-2.f, -4.f}));
    ASSERT(vec2_equal(p.m_AABB.max, (vec2) {12.f, 4.f}));
    PASS();
}

TEST primitive_update_aabb_spline_and_invalid(void)
{
    struct primitive spline;
    primitive_init(&spline, shape_spline, test_color, 0.f, 0.f);
    primitive_set_points(&spline, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&spline, 1, (vec2) {5.f, 10.f});
    primitive_set_points(&spline, 2, (vec2) {10.f, 10.f});
    primitive_set_points(&spline, 3, (vec2) {15.f, 0.f});
    primitive_update_aabb(&spline);
    ASSERT_EQ(6, spline.m_NumArcs);
    ASSERT(aabb_is_valid(spline.m_AABB));
    ASSERT(spline.m_AABB.min.y >= -3.f);
    ASSERT(spline.m_AABB.max.y <= 13.f);
    ASSERT(spline.m_AABB.min.x >= -1.f);
    ASSERT(spline.m_AABB.max.x <= 16.f);
    struct primitive invalid;
    primitive_init(&invalid, shape_invalid, test_color, 0.f, 0.f);
    primitive_update_aabb(&invalid);
    ASSERT(!aabb_is_valid(invalid.m_AABB));
    PASS();
}

TEST primitive_test_mouse_cursor_shape_and_vertices(void)
{
    struct primitive triangle;
    primitive_init(&triangle, shape_triangle, test_color, 0.f, 0.f);
    primitive_set_points(&triangle, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&triangle, 1, (vec2) {10.f, 0.f});
    primitive_set_points(&triangle, 2, (vec2) {0.f, 10.f});
    primitive_update_aabb(&triangle);
    ASSERT(primitive_test_mouse_cursor(&triangle, (vec2) {1.f, 1.f}, false));
    ASSERT(!primitive_test_mouse_cursor(&triangle, (vec2) {9.f, 9.f}, false));
    ASSERT(!primitive_test_mouse_cursor(&triangle, (vec2) {11.f, 0.f}, false));
    ASSERT(primitive_test_mouse_cursor(&triangle, (vec2) {11.f, 0.f}, true));
    PASS();
}

TEST primitive_normalize_expand_round_trip(void)
{
    struct primitive disc;
    primitive_init(&disc, shape_disc, test_color, 20.f, 0.f);
    primitive_set_points(&disc, 0, (vec2) {200.f, 150.f});
    aabb zone = aabb_from_extent((vec2) {100.f, 100.f}, 200.f, 100.f);
    primitive_normalize(&disc, &zone);
    ASSERT_IN_RANGE(0.5f, disc.m_Points[0].x, 1e-6f);
    ASSERT_IN_RANGE(0.5f, disc.m_Points[0].y, 1e-6f);
    ASSERT_IN_RANGE(0.2f, disc.m_Roundness, 1e-6f);
    primitive_expand(&disc, &zone);
    ASSERT_IN_RANGE(200.f, disc.m_Points[0].x, 1e-4f);
    ASSERT_IN_RANGE(150.f, disc.m_Points[0].y, 1e-4f);
    ASSERT_IN_RANGE(20.f, disc.m_Roundness, 1e-4f);
    PASS();
}

TEST primitive_draw_dispatches_all_shapes(void)
{
    struct primitive p;
    primitive_init(&p, shape_disc, test_color, 10.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {10.f, 10.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    primitive_draw_selected(&p, NULL, 0xffffff);
    primitive_draw_aabb(&p, NULL, 0xffffff);
    primitive_init(&p, shape_oriented_box, test_color, 1.f, 4.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 1.f, 0xffffff);
    primitive_init(&p, shape_oriented_ellipse, test_color, 0.f, 4.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    primitive_init(&p, shape_triangle, test_color, 1.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_set_points(&p, 2, (vec2) {0.f, 10.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 1.f, 0xffffff);
    primitive_init(&p, shape_pie, test_color, 0.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    p.m_Aperture = VEC2_PI_2;
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    primitive_init(&p, shape_arc, test_color, 0.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_set_points(&p, 2, (vec2) {10.f, 10.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    primitive_init(&p, shape_spline, test_color, 0.f, 0.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {5.f, 10.f});
    primitive_set_points(&p, 2, (vec2) {10.f, 10.f});
    primitive_set_points(&p, 3, (vec2) {15.f, 0.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    primitive_draw_spline(NULL, p.m_Points, 4, 0.f, 0xffffff);
    primitive_init(&p, shape_trapezoid, test_color, 0.f, 4.f);
    primitive_set_points(&p, 0, (vec2) {0.f, 0.f});
    primitive_set_points(&p, 1, (vec2) {10.f, 0.f});
    primitive_update_aabb(&p);
    primitive_draw(&p, NULL, 0.f, 0xffffff);
    PASS();
}

SUITE(primitive_ops_suite)
{
    RUN_TEST(primitive_init_defaults);
    RUN_TEST(primitive_translate_and_center);
    RUN_TEST(primitive_rotate_quarter_turn);
    RUN_TEST(primitive_scale_grows_about_center);
    RUN_TEST(primitive_distance_to_nearest_point_is_squared);
    RUN_TEST(primitive_update_aabb_disc_and_pie);
    RUN_TEST(primitive_update_aabb_oriented_box_hollow);
    RUN_TEST(primitive_update_aabb_spline_and_invalid);
    RUN_TEST(primitive_test_mouse_cursor_shape_and_vertices);
    RUN_TEST(primitive_normalize_expand_round_trip);
    RUN_TEST(primitive_draw_dispatches_all_shapes);
}
