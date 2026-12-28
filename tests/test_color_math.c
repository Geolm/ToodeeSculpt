#include "../third_party/greatest.h"
#include "../src/system/color.h"
#include "../src/system/vec2.h"

TEST color4f_packed_round_trip_and_srgb(void)
{
    ASSERT_EQ_FMT(0xff0000ffu, color4f_to_packed_color((color4f) {1.f, 0.f, 0.f, 1.f}), "%x");
    ASSERT_EQ_FMT(0xffbababau, color4f_to_packed_color((color4f) {0.5f, 0.5f, 0.5f, 1.f}), "%x");
    ASSERT_EQ_FMT(0u, color4f_to_packed_color((color4f) {0.f, 0.f, 0.f, 0.f}), "%x");
    color4f unpacked = unpacked_color(0xff332211u);
    ASSERT_IN_RANGE(0x11 / 255.f, unpacked.red, 1e-6f);
    ASSERT_IN_RANGE(0x22 / 255.f, unpacked.green, 1e-6f);
    ASSERT_IN_RANGE(0x33 / 255.f, unpacked.blue, 1e-6f);
    ASSERT_IN_RANGE(1.f, unpacked.alpha, 1e-6f);
    ASSERT(packed_color_get_red(0xff332211u) == 0x11);
    ASSERT(packed_color_get_green(0xff332211u) == 0x22);
    ASSERT(packed_color_get_blue(0xff332211u) == 0x33);
    ASSERT(packed_color_get_alpha(0xff332211u) == 0xff);
    PASS();
}

TEST hsv_to_color4f_primary_hues(void)
{
    color4f red = hsv_to_color4f((hsv4f) {0.f, 1.f, 1.f, 1.f});
    ASSERT(vec2_equal((vec2) {red.red, red.green}, (vec2) {1.f, 0.f}) && red.blue == 0.f);
    color4f green = hsv_to_color4f((hsv4f) {120.f, 1.f, 1.f, 1.f});
    ASSERT(green.red == 0.f && green.green == 1.f && green.blue == 0.f);
    color4f blue = hsv_to_color4f((hsv4f) {240.f, 1.f, 1.f, 1.f});
    ASSERT(blue.red == 0.f && blue.green == 0.f && blue.blue == 1.f);
    color4f yellow = hsv_to_color4f((hsv4f) {60.f, 1.f, 1.f, 1.f});
    ASSERT(yellow.red == 1.f && yellow.green == 1.f && yellow.blue == 0.f);
    PASS();
}

TEST color4f_to_hsv_primaries_and_grays(void)
{
    hsv4f red = color4f_to_hsv((color4f) {1.f, 0.f, 0.f, 1.f});
    ASSERT_IN_RANGE(0.f, red.hue, 1e-5f);
    ASSERT_IN_RANGE(1.f, red.saturation, 1e-6f);
    ASSERT_IN_RANGE(1.f, red.value, 1e-6f);
    ASSERT_IN_RANGE(1.f, red.alpha, 1e-6f);
    hsv4f gray = color4f_to_hsv((color4f) {0.5f, 0.5f, 0.5f, 0.25f});
    ASSERT_IN_RANGE(0.f, gray.hue, 0.f);
    ASSERT_IN_RANGE(0.f, gray.saturation, 0.f);
    ASSERT_IN_RANGE(0.5f, gray.value, 1e-6f);
    hsv4f black = color4f_to_hsv((color4f) {0.f, 0.f, 0.f, 1.f});
    ASSERT_IN_RANGE(0.f, black.hue, 0.f);
    ASSERT_IN_RANGE(0.f, black.saturation, 0.f);
    ASSERT_IN_RANGE(0.f, black.value, 0.f);
    PASS();
}

TEST hsv_color4f_round_trip(void)
{
    color4f color = hsv_to_color4f((hsv4f) {30.f, 1.f, 1.f, 1.f});
    hsv4f back = color4f_to_hsv(color);
    ASSERT_IN_RANGE(30.f, back.hue, 1e-4f);
    ASSERT_IN_RANGE(1.f, back.saturation, 1e-6f);
    ASSERT_IN_RANGE(1.f, back.value, 1e-6f);
    PASS();
}

TEST hueshift_ramp_wraps_hue(void)
{
    hueshift_ramp_desc desc = { .hue = 350.f, .hue_shift = 20.f, .saturation = 1.f, .saturation_shift = 0.f, .value = 1.f, .value_shift = 0.f };
    ASSERT_EQ_FMT(0xff0070ffu, hueshift_ramp(&desc, 1.f, 1), "%x");
    hueshift_ramp_desc flat = { .hue = 0.f, .hue_shift = 0.f, .saturation = 1.f, .saturation_shift = 0.f, .value = 1.f, .value_shift = 0.f };
    ASSERT_EQ_FMT(0xff0000ffu, hueshift_ramp(&flat, 0.f, 1), "%x");
    PASS();
}

TEST palette_ramp_clamps_t(void)
{
    packed_color palette[2] = {0xff112233, 0xff445566};
    ASSERT_EQ_FMT(0x80112233u, palette_ramp(palette, 2, 0.f, 0x80), "%x");
    ASSERT_EQ_FMT(0x80112233u, palette_ramp(palette, 2, -1.f, 0x80), "%x");
    ASSERT_EQ_FMT(0x80445566u, palette_ramp(palette, 2, 0.6f, 0x80), "%x");
    ASSERT_EQ_FMT(0x80112233u, palette_ramp(palette, 2, 0.4f, 0x80), "%x");
    PASS();
}

TEST color4f_similar_respects_epsilon(void)
{
    color4f a = {1.f, 0.f, 0.f, 1.f};
    color4f near = {1.01f, 0.f, 0.f, 1.f};
    color4f far = {1.2f, 0.f, 0.f, 1.f};
    ASSERT(color4f_similar(&a, &near, 0.1f));
    ASSERT(!color4f_similar(&a, &far, 0.1f));
    PASS();
}

SUITE(color_math_suite)
{
    RUN_TEST(color4f_packed_round_trip_and_srgb);
    RUN_TEST(hsv_to_color4f_primary_hues);
    RUN_TEST(color4f_to_hsv_primaries_and_grays);
    RUN_TEST(hsv_color4f_round_trip);
    RUN_TEST(hueshift_ramp_wraps_hue);
    RUN_TEST(palette_ramp_clamps_t);
    RUN_TEST(color4f_similar_respects_epsilon);
}
