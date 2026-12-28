#include "../third_party/greatest.h"
#include <math.h>
#include "../src/system/vec2.h"

TEST vec2_arithmetic_and_distance(void)
{
    ASSERT(vec2_equal(vec2_add((vec2) {1.f, 2.f}, (vec2) {3.f, 4.f}), (vec2) {4.f, 6.f}));
    ASSERT(vec2_equal(vec2_sub((vec2) {3.f, 4.f}, (vec2) {1.f, 2.f}), (vec2) {2.f, 2.f}));
    ASSERT(vec2_equal(vec2_mul((vec2) {2.f, 3.f}, (vec2) {4.f, 5.f}), (vec2) {8.f, 15.f}));
    ASSERT(vec2_equal(vec2_div((vec2) {8.f, 9.f}, (vec2) {2.f, 3.f}), (vec2) {4.f, 3.f}));
    ASSERT(vec2_equal(vec2_scale((vec2) {2.f, -3.f}, 2.5f), (vec2) {5.f, -7.5f}));
    ASSERT(vec2_equal(vec2_neg((vec2) {1.f, -2.f}), (vec2) {-1.f, 2.f}));
    ASSERT(vec2_equal(vec2_abs((vec2) {-1.f, 2.f}), (vec2) {1.f, 2.f}));
    ASSERT_IN_RANGE(11.f, vec2_dot((vec2) {1.f, 2.f}, (vec2) {3.f, 4.f}), 1e-6f);
    ASSERT_IN_RANGE(5.f, vec2_length((vec2) {3.f, 4.f}), 1e-6f);
    ASSERT_IN_RANGE(5.f, vec2_distance((vec2) {0.f, 0.f}, (vec2) {3.f, 4.f}), 1e-6f);
    ASSERT_IN_RANGE(25.f, vec2_sq_distance((vec2) {0.f, 0.f}, (vec2) {3.f, 4.f}), 1e-6f);
    ASSERT_IN_RANGE(1.f, vec2_cross((vec2) {1.f, 0.f}, (vec2) {0.f, 1.f}), 1e-6f);
    ASSERT(vec2_equal(vec2_min3((vec2) {1.f, 5.f}, (vec2) {3.f, 2.f}, (vec2) {2.f, 4.f}), (vec2) {1.f, 2.f}));
    ASSERT(vec2_equal(vec2_max3((vec2) {1.f, 5.f}, (vec2) {3.f, 2.f}, (vec2) {2.f, 4.f}), (vec2) {3.f, 5.f}));
    ASSERT(vec2_equal(vec2_skew((vec2) {1.f, 0.f}), (vec2) {0.f, 1.f}));
    PASS();
}

TEST vec2_normalize_handles_zero(void)
{
    vec2 zero = {0.f, 0.f};
    ASSERT_IN_RANGE(0.f, vec2_normalize(&zero), 0.f);
    ASSERT(vec2_equal(zero, (vec2) {0.f, 0.f}));
    vec2 v = {3.f, 4.f};
    ASSERT_IN_RANGE(5.f, vec2_normalize(&v), 1e-6f);
    ASSERT_IN_RANGE(0.6f, v.x, 1e-6f);
    ASSERT_IN_RANGE(0.8f, v.y, 1e-6f);
    PASS();
}

TEST vec2_rotate_and_reflect(void)
{
    vec2 rotated = vec2_rotate((vec2) {1.f, 0.f}, vec2_angle(VEC2_PI_2));
    ASSERT_IN_RANGE(0.f, rotated.x, 1e-5f);
    ASSERT_IN_RANGE(1.f, rotated.y, 1e-5f);
    ASSERT(vec2_equal(vec2_reflect((vec2) {1.f, 0.f}, (vec2) {0.f, 1.f}), (vec2) {1.f, 0.f}));
    ASSERT(vec2_equal(vec2_reflect((vec2) {1.f, 0.f}, (vec2) {1.f, 0.f}), (vec2) {-1.f, 0.f}));
    PASS();
}

TEST vec2_lerp_and_bezier_endpoints(void)
{
    ASSERT(vec2_equal(vec2_lerp((vec2) {0.f, 0.f}, (vec2) {10.f, 20.f}, 0.f), (vec2) {0.f, 0.f}));
    ASSERT(vec2_equal(vec2_lerp((vec2) {0.f, 0.f}, (vec2) {10.f, 20.f}, 1.f), (vec2) {10.f, 20.f}));
    ASSERT(vec2_equal(vec2_lerp((vec2) {0.f, 0.f}, (vec2) {10.f, 20.f}, .5f), (vec2) {5.f, 10.f}));
    ASSERT(vec2_equal(vec2_quadratic_bezier((vec2) {0.f, 0.f}, (vec2) {5.f, 10.f}, (vec2) {10.f, 0.f}, 0.f), (vec2) {0.f, 0.f}));
    ASSERT(vec2_equal(vec2_quadratic_bezier((vec2) {0.f, 0.f}, (vec2) {5.f, 10.f}, (vec2) {10.f, 0.f}, 1.f), (vec2) {10.f, 0.f}));
    ASSERT(vec2_equal(vec2_quadratic_bezier((vec2) {0.f, 0.f}, (vec2) {5.f, 10.f}, (vec2) {10.f, 0.f}, .5f), (vec2) {5.f, 5.f}));
    PASS();
}

TEST vec2_colinear_and_helpers(void)
{
    ASSERT(vec2_colinear((vec2) {0.f, 0.f}, (vec2) {1.f, 1.f}, (vec2) {2.f, 2.f}, 0.2f));
    ASSERT(!vec2_colinear((vec2) {0.f, 0.f}, (vec2) {1.f, 1.f}, (vec2) {2.f, 3.f}, 0.2f));
    ASSERT(vec2_equal(vec2_clamp((vec2) {-1.f, 5.f}, (vec2) {0.f, 0.f}, (vec2) {2.f, 4.f}), (vec2) {0.f, 4.f}));
    ASSERT(vec2_equal(vec2_saturate((vec2) {-1.f, 2.f}), (vec2) {0.f, 1.f}));
    ASSERT(vec2_equal(vec2_floor((vec2) {1.9f, -1.1f}), (vec2) {1.f, -2.f}));
    ASSERT(vec2_equal(vec2_sign((vec2) {-2.f, 3.f}), (vec2) {-1.f, 1.f}));
    ASSERT_IN_RANGE(2.5f, float_lerp(0.f, 10.f, .25f), 1e-6f);
    ASSERT_IN_RANGE(3.f, float_clamp(5.f, 0.f, 3.f), 0.f);
    ASSERT_IN_RANGE(-1.f, float_sign(-2.f), 0.f);
    PASS();
}

SUITE(vec2_suite)
{
    RUN_TEST(vec2_arithmetic_and_distance);
    RUN_TEST(vec2_normalize_handles_zero);
    RUN_TEST(vec2_rotate_and_reflect);
    RUN_TEST(vec2_lerp_and_bezier_endpoints);
    RUN_TEST(vec2_colinear_and_helpers);
}
