#include "../third_party/greatest.h"
#include "../src/system/aabb.h"

TEST aabb_constructors_and_accessors(void)
{
    aabb box = aabb_from_extent((vec2) {1.f, 2.f}, 10.f, 20.f);
    ASSERT(vec2_equal(box.min, (vec2) {1.f, 2.f}));
    ASSERT(vec2_equal(box.max, (vec2) {11.f, 22.f}));
    ASSERT(aabb_is_valid(box));
    ASSERT(!aabb_is_valid(aabb_invalid()));
    ASSERT(vec2_equal(aabb_get_size(&box), (vec2) {10.f, 20.f}));
    ASSERT(vec2_equal(aabb_get_center(&box), (vec2) {6.f, 12.f}));
    ASSERT(vec2_equal(aabb_get_vertex(&box, aabb_top_left), (vec2) {1.f, 2.f}));
    ASSERT(vec2_equal(aabb_get_vertex(&box, aabb_top_right), (vec2) {11.f, 2.f}));
    ASSERT(vec2_equal(aabb_get_vertex(&box, aabb_bottom_left), (vec2) {1.f, 22.f}));
    ASSERT(vec2_equal(aabb_get_vertex(&box, aabb_botton_right), (vec2) {11.f, 22.f}));
    ASSERT(vec2_equal(aabb_from_circle((vec2) {5.f, 5.f}, 2.f).min, (vec2) {3.f, 3.f}));
    ASSERT(vec2_equal(aabb_from_circle((vec2) {5.f, 5.f}, 2.f).max, (vec2) {7.f, 7.f}));
    ASSERT(vec2_equal(aabb_from_center((vec2) {5.f, 5.f}, (vec2) {1.f, 2.f}).min, (vec2) {4.f, 3.f}));
    ASSERT(vec2_equal(aabb_from_triangle((vec2) {0.f, 0.f}, (vec2) {10.f, 3.f}, (vec2) {4.f, 8.f}).max, (vec2) {10.f, 8.f}));
    PASS();
}

TEST aabb_grow_merge_scale_encompass(void)
{
    aabb box = aabb_from_extent((vec2) {0.f, 0.f}, 10.f, 10.f);
    aabb_grow(&box, (vec2) {1.f, 2.f});
    ASSERT(vec2_equal(box.min, (vec2) {-1.f, -2.f}));
    ASSERT(vec2_equal(box.max, (vec2) {11.f, 12.f}));
    aabb other = aabb_from_extent((vec2) {20.f, 5.f}, 5.f, 5.f);
    aabb merged = aabb_merge(box, other);
    ASSERT(vec2_equal(merged.min, (vec2) {-1.f, -2.f}));
    ASSERT(vec2_equal(merged.max, (vec2) {25.f, 12.f}));
    aabb scaled = aabb_from_extent((vec2) {0.f, 0.f}, 10.f, 10.f);
    aabb_scale(&scaled, 2.f);
    ASSERT(vec2_equal(scaled.min, (vec2) {-5.f, -5.f}));
    ASSERT(vec2_equal(scaled.max, (vec2) {15.f, 15.f}));
    aabb box2 = aabb_invalid();
    aabb_encompass(&box2, (vec2) {3.f, 4.f});
    aabb_encompass(&box2, (vec2) {1.f, 9.f});
    ASSERT(vec2_equal(box2.min, (vec2) {1.f, 4.f}));
    ASSERT(vec2_equal(box2.max, (vec2) {3.f, 9.f}));
    PASS();
}

TEST aabb_uv_bilinear_round_trip(void)
{
    aabb box = aabb_from_extent((vec2) {10.f, 20.f}, 40.f, 60.f);
    vec2 uv = aabb_get_uv(&box, (vec2) {30.f, 50.f});
    ASSERT(vec2_equal(uv, (vec2) {.5f, .5f}));
    ASSERT(vec2_equal(aabb_bilinear(&box, uv), (vec2) {30.f, 50.f}));
    ASSERT(vec2_equal(aabb_get_uv_clamped(&box, (vec2) {-100.f, 500.f}), (vec2) {0.f, 1.f}));
    aabb target = aabb_from_extent((vec2) {0.f, 0.f}, 100.f, 100.f);
    ASSERT(vec2_equal(aabb_project(&box, &target, (vec2) {30.f, 50.f}), (vec2) {50.f, 50.f}));
    ASSERT(aabb_test_point(&box, (vec2) {10.f, 20.f}));
    ASSERT(aabb_test_point(&box, (vec2) {50.f, 80.f}));
    ASSERT(!aabb_test_point(&box, (vec2) {50.1f, 40.f}));
    PASS();
}

TEST aabb_from_obb_and_capsule_and_trapezoid(void)
{
    aabb obb = aabb_from_obb((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f);
    ASSERT(vec2_equal(obb.min, (vec2) {0.f, -2.f}));
    ASSERT(vec2_equal(obb.max, (vec2) {10.f, 2.f}));
    aabb rounded = aabb_from_rounded_obb((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 4.f, 1.f);
    ASSERT(vec2_equal(rounded.min, (vec2) {-1.f, -3.f}));
    ASSERT(vec2_equal(rounded.max, (vec2) {11.f, 3.f}));
    aabb capsule = aabb_from_capsule((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f);
    ASSERT(vec2_equal(capsule.min, (vec2) {-2.f, -2.f}));
    ASSERT(vec2_equal(capsule.max, (vec2) {12.f, 2.f}));
    aabb trapezoid = aabb_from_trapezoid((vec2) {0.f, 0.f}, (vec2) {10.f, 0.f}, 2.f, 4.f);
    ASSERT(vec2_equal(trapezoid.min, (vec2) {0.f, -4.f}));
    ASSERT(vec2_equal(trapezoid.max, (vec2) {10.f, 4.f}));
    PASS();
}

TEST aabb_from_bezier_bounds_curve(void)
{
    aabb box = aabb_from_bezier((vec2) {0.f, 0.f}, (vec2) {5.f, 10.f}, (vec2) {10.f, 0.f});
    ASSERT_IN_RANGE(0.f, box.min.x, 1e-5f);
    ASSERT_IN_RANGE(10.f, box.max.x, 1e-5f);
    ASSERT_IN_RANGE(5.f, box.max.y, 1e-4f);
    ASSERT_IN_RANGE(0.f, box.min.y, 1e-5f);
    aabb flat = aabb_from_bezier((vec2) {0.f, 0.f}, (vec2) {5.f, 0.f}, (vec2) {10.f, 0.f});
    ASSERT(vec2_equal(flat.min, (vec2) {0.f, 0.f}));
    ASSERT(vec2_equal(flat.max, (vec2) {10.f, 0.f}));
    PASS();
}

SUITE(aabb_suite)
{
    RUN_TEST(aabb_constructors_and_accessors);
    RUN_TEST(aabb_grow_merge_scale_encompass);
    RUN_TEST(aabb_uv_bilinear_round_trip);
    RUN_TEST(aabb_from_obb_and_capsule_and_trapezoid);
    RUN_TEST(aabb_from_bezier_bounds_curve);
}
