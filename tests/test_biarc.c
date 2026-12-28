#include "../third_party/greatest.h"
#include <math.h>
#include "../src/system/biarc.h"

TEST bezier_from_path_keeps_endpoints(void)
{
    vec2 output[3];
    bezier_from_path((vec2) {0.f, 0.f}, (vec2) {5.f, 10.f}, (vec2) {10.f, 0.f}, output);
    ASSERT(vec2_equal(output[0], (vec2) {0.f, 0.f}));
    ASSERT(vec2_equal(output[2], (vec2) {10.f, 0.f}));
    ASSERT(isfinite(output[1].x) && isfinite(output[1].y));
    PASS();
}

TEST biarc_from_path_straight_line_is_line(void)
{
    struct arc arcs[2];
    biarc_from_path((vec2) {0.f, 0.f}, (vec2) {5.f, 0.f}, (vec2) {10.f, 0.f}, arcs);
    ASSERT(arcs[0].radius < 0.f);
    ASSERT(arcs[1].radius < 0.f);
    PASS();
}

TEST biarc_spline_arc_counts(void)
{
    struct arc arcs[16];
    vec2 two[2] = {{0.f, 0.f}, {10.f, 0.f}};
    vec2 three[3] = {{0.f, 0.f}, {5.f, 10.f}, {10.f, 0.f}};
    vec2 four[4] = {{0.f, 0.f}, {5.f, 10.f}, {10.f, 10.f}, {15.f, 0.f}};
    ASSERT_EQ(0, biarc_spline(two, 2, arcs));
    ASSERT_EQ(4, biarc_spline(three, 3, arcs));
    ASSERT_EQ(6, biarc_spline(four, 4, arcs));
    for(uint32_t i = 0; i < 6; ++i)
        ASSERT(isfinite(arcs[i].radius));
    PASS();
}

TEST biarc_spline_colinear_points_are_lines(void)
{
    struct arc arcs[6];
    vec2 points[4] = {{0.f, 0.f}, {5.f, 0.f}, {10.f, 0.f}, {15.f, 0.f}};
    ASSERT_EQ(6, biarc_spline(points, 4, arcs));
    for(uint32_t i = 0; i < 6; ++i)
        ASSERT(arcs[i].radius < 0.f);
    PASS();
}

TEST initial_tangent_guess_endpoints_and_middle(void)
{
    vec2 points[3] = {{0.f, 0.f}, {10.f, 0.f}, {10.f, 10.f}};
    ASSERT_IN_RANGE(0.f, initial_tangent_guess(points, 3, 0), 1e-6f);
    ASSERT_IN_RANGE(VEC2_PI_4, initial_tangent_guess(points, 3, 1), 1e-6f);
    ASSERT_IN_RANGE(VEC2_PI_2, initial_tangent_guess(points, 3, 2), 1e-6f);
    ASSERT_IN_RANGE(0.f, initial_tangent_guess(points, 2, 0), 0.f);
    PASS();
}

TEST biarc_tessellate_straight_line_single_arc(void)
{
    struct arc arcs[16];
    uint32_t num_arcs = 99;
    biarc_tessellate((vec2) {0.f, 0.f}, (vec2) {5.f, 0.f}, (vec2) {10.f, 0.f}, 3, 0.1f, arcs, &num_arcs);
    ASSERT_EQ(1, num_arcs);
    ASSERT(arcs[0].radius < 0.f);
    PASS();
}

SUITE(biarc_suite)
{
    RUN_TEST(bezier_from_path_keeps_endpoints);
    RUN_TEST(biarc_from_path_straight_line_is_line);
    RUN_TEST(biarc_spline_arc_counts);
    RUN_TEST(biarc_spline_colinear_points_are_lines);
    RUN_TEST(initial_tangent_guess_endpoints_and_middle);
    RUN_TEST(biarc_tessellate_straight_line_single_arc);
}
