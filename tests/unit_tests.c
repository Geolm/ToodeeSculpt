#include "../third_party/greatest.h"
#include <string.h>

#include "../third_party/sv.h"
#include "../src/renderer/renderer.h"
#include "../src/editor/primitive.h"
#include "../src/editor/primitive_list.h"
#include "../src/system/serializer.h"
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

static bool name_view_matches(String_View view, const char* expected)
{
    return sv_eq(view, sv_from_cstr(expected));
}

TEST primitive_shape_names(void)
{
    ASSERT(name_view_matches(primitive_shape_name(shape_disc), "disc"));
    ASSERT(name_view_matches(primitive_shape_name(shape_oriented_box), "box"));
    ASSERT(name_view_matches(primitive_shape_name(shape_oriented_ellipse), "ellipse"));
    ASSERT(name_view_matches(primitive_shape_name(shape_triangle), "triangle"));
    ASSERT(name_view_matches(primitive_shape_name(shape_pie), "pie"));
    ASSERT(name_view_matches(primitive_shape_name(shape_arc), "arc"));
    ASSERT(name_view_matches(primitive_shape_name(shape_spline), "spline"));
    ASSERT(name_view_matches(primitive_shape_name(shape_trapezoid), "trapezoid"));
    ASSERT(name_view_matches(primitive_shape_name(shape_invalid), "unknown"));
    PASS();
}

TEST primitive_unique_names_increment_per_shape(void)
{
    plist_init(16);
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };

    struct primitive first;
    primitive_init(&first, shape_disc, color, 10.f, 0.f);
    ASSERT(primitive_name(&first).count == 0);
    primitive_assign_unique_name(&first);
    ASSERT(name_view_matches(primitive_name(&first), "disc_0"));
    plist_push(&first);

    struct primitive second;
    primitive_init(&second, shape_disc, color, 10.f, 0.f);
    primitive_assign_unique_name(&second);
    ASSERT(name_view_matches(primitive_name(&second), "disc_1"));
    plist_push(&second);

    struct primitive triangle;
    primitive_init(&triangle, shape_triangle, color, 10.f, 0.f);
    primitive_assign_unique_name(&triangle);
    ASSERT(name_view_matches(primitive_name(&triangle), "triangle_0"));
    plist_push(&triangle);

    plist_terminate();
    PASS();
}

TEST primitive_name_survives_serialize_round_trip(void)
{
    color4f color = { .red = 0.25f, .green = 0.5f, .blue = 0.75f, .alpha = 1.f };
    struct primitive original;
    primitive_init(&original, shape_triangle, color, 5.f, 0.f);
    primitive_set_points(&original, 0, (vec2) { 0.f, 0.f });
    primitive_set_points(&original, 1, (vec2) { 10.f, 0.f });
    primitive_set_points(&original, 2, (vec2) { 0.f, 10.f });
    original.m_NameLength = 10;
    memcpy(original.m_Name, "triangle_9", 10);

    uint8_t buffer[4096];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    primitive_serialize(&original, &serializer);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);

    struct primitive loaded;
    memset(&loaded, 0, sizeof(loaded));
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    primitive_deserialize(&loaded, &serializer, 2, 9);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT(name_view_matches(primitive_name(&loaded), "triangle_9"));
    ASSERT_EQ(loaded.m_Shape, original.m_Shape);
    ASSERT_EQ(loaded.m_NameLength, original.m_NameLength);
    PASS();
}

TEST primitive_deserialize_without_name_stays_unnamed(void)
{
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };
    struct primitive original;
    primitive_init(&original, shape_disc, color, 10.f, 0.f);
    primitive_set_points(&original, 0, (vec2) { 1.f, 2.f });

    uint8_t buffer[4096];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    serializer_write_struct(&serializer, original.m_Shape);
    serializer_write_blob(&serializer, original.m_Points, sizeof(vec2));
    serializer_write_float(&serializer, original.m_Roundness);
    serializer_write_float(&serializer, original.m_Thickness);
    serializer_write_struct(&serializer, original.m_Fillmode);
    serializer_write_struct(&serializer, original.m_Color);

    struct primitive loaded;
    memset(&loaded, 0, sizeof(loaded));
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    primitive_deserialize(&loaded, &serializer, 2, 8);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT(primitive_name(&loaded).count == 0);
    PASS();
}

SUITE(primitive_suite)
{
    RUN_TEST(primitive_point_counts_match_shape);
    RUN_TEST(primitive_shape_names);
    RUN_TEST(primitive_unique_names_increment_per_shape);
    RUN_TEST(primitive_name_survives_serialize_round_trip);
    RUN_TEST(primitive_deserialize_without_name_stays_unnamed);
}

static void make_disc_at(struct primitive* p, float x)
{
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };
    primitive_init(p, shape_disc, color, 10.f, 0.f);
    primitive_set_points(p, 0, (vec2) { x, 0.f });
}

TEST plist_push_drops_beyond_capacity(void)
{
    plist_init(PRIMITIVE_LIST_CAPACITY);
    struct primitive disc;
    for(uint32_t i = 0; i < PRIMITIVE_LIST_CAPACITY; ++i)
    {
        make_disc_at(&disc, (float)i);
        plist_push(&disc);
    }
    ASSERT_EQ(PRIMITIVE_LIST_CAPACITY, plist_size());
    make_disc_at(&disc, -1.f);
    plist_push(&disc);
    ASSERT_EQ(PRIMITIVE_LIST_CAPACITY, plist_size());
    ASSERT(plist_get(0)->m_Points[0].x == 0.f);
    plist_terminate();
    PASS();
}

TEST plist_resize_clamps_to_capacity(void)
{
    plist_init(16);
    plist_resize(10000);
    ASSERT_EQ(PRIMITIVE_LIST_CAPACITY, plist_size());
    plist_resize(3);
    ASSERT_EQ(3, plist_size());
    plist_terminate();
    PASS();
}

TEST plist_insert_at_end_and_erase_shifts(void)
{
    plist_init(16);
    struct primitive disc;
    make_disc_at(&disc, 0.f);
    plist_push(&disc);
    make_disc_at(&disc, 1.f);
    plist_push(&disc);
    make_disc_at(&disc, 2.f);
    plist_push(&disc);
    make_disc_at(&disc, 9.f);
    plist_insert(3, &disc);
    ASSERT_EQ(4, plist_size());
    ASSERT(plist_get(3)->m_Points[0].x == 9.f);
    make_disc_at(&disc, 8.f);
    plist_insert(0, &disc);
    ASSERT_EQ(5, plist_size());
    ASSERT(plist_get(0)->m_Points[0].x == 8.f);
    ASSERT(plist_get(1)->m_Points[0].x == 0.f);
    plist_erase(1);
    ASSERT_EQ(4, plist_size());
    ASSERT(plist_get(0)->m_Points[0].x == 8.f);
    ASSERT(plist_get(1)->m_Points[0].x == 1.f);
    plist_terminate();
    PASS();
}

TEST plist_deserialize_clamps_oversized_file(void)
{
    uint8_t buffer[32768];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    serializer_write_size_t(&serializer, 514);
    struct primitive disc;
    for(uint32_t i = 0; i < 514; ++i)
    {
        make_disc_at(&disc, (float)i);
        primitive_serialize(&disc, &serializer);
    }
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);

    plist_init(16);
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    plist_deserialize(&serializer, 2, 9, false, NULL);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT_EQ(PRIMITIVE_LIST_CAPACITY, plist_size());
    ASSERT(plist_get(511)->m_Points[0].x == 511.f);
    plist_terminate();
    PASS();
}

SUITE(plist_suite)
{
    RUN_TEST(plist_push_drops_beyond_capacity);
    RUN_TEST(plist_resize_clamps_to_capacity);
    RUN_TEST(plist_insert_at_end_and_erase_shifts);
    RUN_TEST(plist_deserialize_clamps_oversized_file);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv)
{
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(color_suite);
    RUN_SUITE(primitive_suite);
    RUN_SUITE(plist_suite);
    RUN_SUITE(ui_suite);
    GREATEST_MAIN_END();
}
