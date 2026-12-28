#include "../third_party/greatest.h"
#include "../src/system/point_in.h"

TEST point_in_triangle_and_disc(void)
{
    ASSERT(point_in_triangle((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, (vec2) {0.f, 10.f}, (vec2) {1.f, 1.f}));
    ASSERT(!point_in_triangle((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, (vec2) {0.f, 10.f}, (vec2) {9.f, 9.f}));
    ASSERT(point_in_triangle((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, (vec2) {0.f, 10.f}, (vec2) {0.f, 0.f}));
    ASSERT(point_in_disc((vec2) {0.f, 0.f}, 10.f, (vec2) {10.f, 0.f}));
    ASSERT(!point_in_disc((vec2) {0.f, 0.f}, 10.f, (vec2) {10.1f, 0.f}));
    PASS();
}

TEST point_in_oriented_box_and_ellipse(void)
{
    ASSERT(point_in_oriented_box((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 0.f}));
    ASSERT(point_in_oriented_box((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 2.f}));
    ASSERT(!point_in_oriented_box((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 2.1f}));
    ASSERT(!point_in_oriented_box((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {-1.f, 0.f}));
    ASSERT(point_in_ellipse((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 0.f}));
    ASSERT(point_in_ellipse((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 2.f}));
    ASSERT(point_in_ellipse((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {10.f, 0.f}));
    ASSERT(!point_in_ellipse((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {5.f, 5.f}));
    ASSERT(!point_in_ellipse((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, (vec2) {10.1f, 0.f}));
    PASS();
}

TEST point_in_pie_circle_and_arc(void)
{
    ASSERT(point_in_pie((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, 10.f, VEC2_PI_2, (vec2) {4.f, 4.f}));
    ASSERT(!point_in_pie((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, 10.f, VEC2_PI_2, (vec2) {-1.f, 0.f}));
    ASSERT(!point_in_pie((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, 10.f, VEC2_PI_2, (vec2) {11.f, 0.f}));
    ASSERT(point_in_circle((vec2) {0.f, 0.f}, 10.f, 4.f, (vec2) {9.f, 0.f}));
    ASSERT(point_in_circle((vec2) {0.f, 0.f}, 10.f, 4.f, (vec2) {12.f, 0.f}));
    ASSERT(!point_in_circle((vec2) {0.f, 0.f}, 10.f, 4.f, (vec2) {7.f, 0.f}));
    ASSERT(!point_in_circle((vec2) {0.f, 0.f}, 10.f, 4.f, (vec2) {12.1f, 0.f}));
    ASSERT(point_in_arc((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, VEC2_PI_2, 10.f, 4.f, (vec2) {7.f, 7.f}));
    ASSERT(!point_in_arc((vec2) {0.f, 0.f}, (vec2) {1.f, 0.f}, VEC2_PI_2, 10.f, 4.f, (vec2) {-10.f, 0.f}));
    PASS();
}

TEST point_in_trapezoid_shape(void)
{
    ASSERT(point_in_trapezoid((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f, 4.f, (vec2) {5.f, 0.f}));
    ASSERT(point_in_trapezoid((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f, 4.f, (vec2) {5.f, 2.9f}));
    ASSERT(!point_in_trapezoid((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f, 4.f, (vec2) {5.f, 3.1f}));
    ASSERT(!point_in_trapezoid((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f, 4.f, (vec2) {10.f, 5.f}));
    PASS();
}

SUITE(point_in_suite)
{
    RUN_TEST(point_in_triangle_and_disc);
    RUN_TEST(point_in_oriented_box_and_ellipse);
    RUN_TEST(point_in_pie_circle_and_arc);
    RUN_TEST(point_in_trapezoid_shape);
}
