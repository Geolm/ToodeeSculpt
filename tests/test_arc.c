#include "../third_party/greatest.h"
#include <math.h>
#include "../src/system/arc.h"

TEST circle_from_points_equilateral(void)
{
    vec2 center;
    float radius;
    circle_from_points((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, (vec2) {0.5f, 0.8660254f}, &center, &radius);
    ASSERT_IN_RANGE(0.5f, center.x, 1e-5f);
    ASSERT_IN_RANGE(0.28867513f, center.y, 1e-5f);
    ASSERT_IN_RANGE(0.57735027f, radius, 1e-5f);
    PASS();
}

TEST circle_from_points_colinear(void)
{
    vec2 center = {0.f, 0.f};
    float radius = 0.f;
    circle_from_points((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, (vec2) {2.f, 0.f}, &center, &radius);
    ASSERT_IN_RANGE(-1.f, radius, 0.f);
    PASS();
}

TEST arc_from_points_aperture(void)
{
    vec2 center, direction;
    float aperture, radius;
    arc_from_points((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, (vec2) {0.5f, 0.8660254f}, &center, &direction, &aperture, &radius);
    ASSERT(radius > 0.f);
    ASSERT_IN_RANGE(1.f, vec2_length(direction), 1e-5f);
    ASSERT_IN_RANGE(2.f * VEC2_PI / 3.f, aperture, 1e-4f);
    PASS();
}

TEST aabb_from_arc_cardinal_points(void)
{
    aabb box = aabb_from_arc((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, 10.f, VEC2_PI_2);
    ASSERT_IN_RANGE(0.f, box.min.x, 1e-5f);
    ASSERT_IN_RANGE(-10.f, box.min.y, 1e-5f);
    ASSERT_IN_RANGE(10.f, box.max.x, 1e-5f);
    ASSERT_IN_RANGE(10.f, box.max.y, 1e-5f);
    PASS();
}

TEST aabb_from_arc_negative_radius_is_line(void)
{
    aabb box = aabb_from_arc((vec2) {1.f, 2.f}, (vec2) {3.f, 4.f}, -1.f, 0.f);
    ASSERT(vec2_equal(box.min, (vec2) {1.f, 2.f}));
    ASSERT(vec2_equal(box.max, (vec2) {3.f, 4.f}));
    PASS();
}

TEST aabb_from_pie_includes_center(void)
{
    aabb box = aabb_from_pie((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, 10.f, VEC2_PI_2);
    ASSERT_IN_RANGE(0.f, box.min.x, 1e-5f);
    ASSERT_IN_RANGE(-10.f, box.min.y, 1e-5f);
    ASSERT_IN_RANGE(10.f, box.max.x, 1e-5f);
    ASSERT_IN_RANGE(10.f, box.max.y, 1e-5f);
    PASS();
}

SUITE(arc_suite)
{
    RUN_TEST(circle_from_points_equilateral);
    RUN_TEST(circle_from_points_colinear);
    RUN_TEST(arc_from_points_aperture);
    RUN_TEST(aabb_from_arc_cardinal_points);
    RUN_TEST(aabb_from_arc_negative_radius_is_line);
    RUN_TEST(aabb_from_pie_includes_center);
}
