#include "../third_party/greatest.h"
#include "../src/renderer/renderer.h"

TEST draw_color_rgba_packs_abgr(void)
{
    ASSERT_EQ_FMT(0xff332211u, draw_color_rgba(0x11, 0x22, 0x33, 0xff), "%x");
    ASSERT_EQ_FMT(0x80341210u, draw_color_rgba(0x10, 0x12, 0x34, 0x80), "%x");
    PASS();
}

TEST draw_color_rgb_keeps_rgb_and_sets_alpha(void)
{
    ASSERT_EQ_FMT(0x80ae8f8cu, draw_color_rgb(0xae8f8c, 128), "%x");
    PASS();
}

TEST draw_color_with_alpha_preserves_rgb(void)
{
    ASSERT_EQ_FMT(0x40ae8f8cu, draw_color_with_alpha(0xffae8f8c, 0x40), "%x");
    PASS();
}

TEST draw_color_from_float_scales_components(void)
{
    ASSERT_EQ_FMT(0xffff7f3fu, draw_color_from_float(0.25f, 0.5f, 1.f, 1.f), "%x");
    PASS();
}

SUITE(color_suite)
{
    RUN_TEST(draw_color_rgba_packs_abgr);
    RUN_TEST(draw_color_rgb_keeps_rgb_and_sets_alpha);
    RUN_TEST(draw_color_with_alpha_preserves_rgb);
    RUN_TEST(draw_color_from_float_scales_components);
}
