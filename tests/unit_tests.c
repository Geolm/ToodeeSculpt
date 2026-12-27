#include "../third_party/greatest.h"

#include "../src/renderer/renderer.h"
#include "../src/editor/primitive.h"
#include "../src/ui/ui.h"
#include "../src/ui/ui_internal.h"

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

TEST primitive_point_counts_match_shape(void)
{
    ASSERT_EQ(1, primitive_get_num_points(shape_disc));
    ASSERT_EQ(2, primitive_get_num_points(shape_oriented_box));
    ASSERT_EQ(2, primitive_get_num_points(shape_oriented_ellipse));
    ASSERT_EQ(3, primitive_get_num_points(shape_triangle));
    ASSERT_EQ(2, primitive_get_num_points(shape_pie));
    ASSERT_EQ(3, primitive_get_num_points(shape_arc));
    ASSERT_EQ(4, primitive_get_num_points(shape_spline));
    ASSERT_EQ(2, primitive_get_num_points(shape_uneven_capsule));
    ASSERT_EQ(2, primitive_get_num_points(shape_trapezoid));
    ASSERT_EQ(0, primitive_get_num_points(shape_invalid));
    PASS();
}

TEST ui_clay_color_packs_abgr(void)
{
    ASSERT_EQ_FMT(0xff332211u, ui_clay_color_to_draw_color(17.f, 34.f, 51.f, 255.f), "%x");
    ASSERT_EQ_FMT(0x8043210fu, ui_clay_color_to_draw_color(15.f, 33.f, 67.f, 128.f), "%x");
    PASS();
}

TEST ui_init_creates_context(void)
{
    struct linear_allocator alloc;
    ASSERT(linear_init(&alloc, 8 * 1024 * 1024));
    struct ui_context* ui = ui_init(&alloc, NULL);
    ASSERT(ui != NULL);
    ui_update_pointer(ui, 10.f, 20.f, true);
    ASSERT(linear_release(&alloc));
    PASS();
}

TEST ui_pointer_edges_track_press_and_release(void)
{
    struct linear_allocator alloc;
    ASSERT(linear_init(&alloc, 8 * 1024 * 1024));
    struct ui_context* ui = ui_init(&alloc, NULL);
    ASSERT(ui != NULL);

    ui_update_pointer(ui, 0.f, 0.f, false);
    ASSERT(ui->pointer_pressed_this_frame == false);
    ASSERT(ui->pointer_released_this_frame == false);

    ui_update_pointer(ui, 0.f, 0.f, true);
    ASSERT(ui->pointer_pressed_this_frame == true);
    ASSERT(ui->pointer_released_this_frame == false);

    ui_update_pointer(ui, 0.f, 0.f, true);
    ASSERT(ui->pointer_pressed_this_frame == false);

    ui_update_pointer(ui, 0.f, 0.f, false);
    ASSERT(ui->pointer_pressed_this_frame == false);
    ASSERT(ui->pointer_released_this_frame == true);

    ui_update_pointer(ui, 0.f, 0.f, false);
    ASSERT(ui->pointer_released_this_frame == false);

    ASSERT(linear_release(&alloc));
    PASS();
}

SUITE(color_suite)
{
    RUN_TEST(draw_color_rgba_packs_abgr);
    RUN_TEST(draw_color_rgb_keeps_rgb_and_sets_alpha);
    RUN_TEST(draw_color_with_alpha_preserves_rgb);
    RUN_TEST(draw_color_from_float_scales_components);
}

SUITE(ui_suite)
{
    RUN_TEST(ui_clay_color_packs_abgr);
    RUN_TEST(ui_init_creates_context);
    RUN_TEST(ui_pointer_edges_track_press_and_release);
}

SUITE(primitive_suite)
{
    RUN_TEST(primitive_point_counts_match_shape);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv)
{
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(color_suite);
    RUN_SUITE(primitive_suite);
    RUN_SUITE(ui_suite);
    GREATEST_MAIN_END();
}
