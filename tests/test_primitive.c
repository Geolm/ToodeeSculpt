#include "../third_party/greatest.h"
#include <string.h>

#include "../third_party/sv.h"
#include "../src/renderer/renderer.h"
#include "../src/editor/primitive.h"
#include "../src/editor/primitive_list.h"
#include "../src/system/serializer.h"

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
    original.name_length = 10;
    memcpy(original.name, "triangle_9", 10);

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
    ASSERT_EQ(loaded.shape, original.shape);
    ASSERT_EQ(loaded.name_length, original.name_length);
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
    serializer_write_struct(&serializer, original.shape);
    serializer_write_blob(&serializer, original.points, sizeof(vec2));
    serializer_write_float(&serializer, original.roundness);
    serializer_write_float(&serializer, original.thickness);
    serializer_write_struct(&serializer, original.fill_mode);
    serializer_write_struct(&serializer, original.color);

    struct primitive loaded;
    memset(&loaded, 0, sizeof(loaded));
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    primitive_deserialize(&loaded, &serializer, 2, 8);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT(primitive_name(&loaded).count == 0);
    PASS();
}

//----------------------------------------------------------------------------------------------------------------------------
static enum primitive_fillmode deserialize_stored_fillmode(uint32_t stored)
{
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };
    vec2 point = { 1.f, 2.f };
    uint8_t buffer[4096];
    uint32_t stored_value = stored;
    enum primitive_shape shape = shape_disc;
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    serializer_write_struct(&serializer, shape);
    serializer_write_blob(&serializer, &point, sizeof(point));
    serializer_write_float(&serializer, 10.f);
    serializer_write_float(&serializer, 0.f);
    serializer_write_struct(&serializer, stored_value);
    serializer_write_struct(&serializer, color);

    struct primitive loaded;
    memset(&loaded, 0, sizeof(loaded));
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    primitive_deserialize(&loaded, &serializer, 2, 8);
    if (serializer_get_status(&serializer) != serializer_no_error)
        return fill_last;
    return loaded.fill_mode;
}

//----------------------------------------------------------------------------------------------------------------------------
TEST primitive_deserialize_pre_2_10_fillmode_migrates(void)
{
    ASSERT_EQ(fill_solid, deserialize_stored_fillmode(0));
    ASSERT_EQ(fill_solid, deserialize_stored_fillmode(1));
    ASSERT_EQ(fill_hollow, deserialize_stored_fillmode(2));
    PASS();
}

SUITE(primitive_suite)
{
    RUN_TEST(primitive_point_counts_match_shape);
    RUN_TEST(primitive_shape_names);
    RUN_TEST(primitive_unique_names_increment_per_shape);
    RUN_TEST(primitive_name_survives_serialize_round_trip);
    RUN_TEST(primitive_deserialize_without_name_stays_unnamed);
    RUN_TEST(primitive_deserialize_pre_2_10_fillmode_migrates);
}

static void make_disc_at(struct primitive* p, float x)
{
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };
    primitive_init(p, shape_disc, color, 10.f, 0.f);
    primitive_set_points(p, 0, (vec2) { x, 0.f });
}

//-----------------------------------------------------------------------------------------------------------------------------
static void write_legacy_primitive(serializer_context* serializer, enum primitive_shape shape, float x)
{
    vec2 points[3] = { {x, 0.f}, {x + 1.f, 0.f}, {x, 1.f} };
    color4f color = { .red = 1.f, .green = 1.f, .blue = 1.f, .alpha = 1.f };
    uint32_t dummy = 0;
    serializer_write_blob(serializer, points, sizeof(points));
    serializer_write_struct(serializer, shape);
    serializer_write_float(serializer, 10.f);
    if (shape == shape_uneven_capsule || shape == shape_trapezoid)
        serializer_write_float(serializer, 2.f);
    serializer_write_float(serializer, 0.f);
    serializer_write_uint8_t(serializer, 0);
    serializer_write_struct(serializer, dummy);
    serializer_write_struct(serializer, color);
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
    ASSERT(plist_get(0)->points[0].x == 0.f);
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
    ASSERT(plist_get(3)->points[0].x == 9.f);
    make_disc_at(&disc, 8.f);
    plist_insert(0, &disc);
    ASSERT_EQ(5, plist_size());
    ASSERT(plist_get(0)->points[0].x == 8.f);
    ASSERT(plist_get(1)->points[0].x == 0.f);
    plist_erase(1);
    ASSERT_EQ(4, plist_size());
    ASSERT(plist_get(0)->points[0].x == 8.f);
    ASSERT(plist_get(1)->points[0].x == 1.f);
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
    ASSERT(plist_get(511)->points[0].x == 511.f);
    plist_terminate();
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST plist_deserialize_discards_unsupported_legacy_shapes(void)
{
    uint8_t buffer[4096];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    serializer_write_size_t(&serializer, 5);
    write_legacy_primitive(&serializer, shape_disc, 0.f);
    write_legacy_primitive(&serializer, shape_spline, 1.f);
    write_legacy_primitive(&serializer, shape_uneven_capsule, 2.f);
    write_legacy_primitive(&serializer, shape_invalid, 3.f);
    write_legacy_primitive(&serializer, shape_disc, 4.f);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);

    plist_init(16);
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    bool discarded = plist_deserialize_filtered(&serializer, 2, 2, false, NULL);
    ASSERT(discarded);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT_EQ(2, plist_size());
    ASSERT_EQ(shape_disc, plist_get(0)->shape);
    ASSERT_EQ(shape_disc, plist_get(1)->shape);
    ASSERT_EQ(0.f, plist_get(0)->points[0].x);
    ASSERT_EQ(4.f, plist_get(1)->points[0].x);
    plist_terminate();
    PASS();
}

SUITE(plist_suite)
{
    RUN_TEST(plist_push_drops_beyond_capacity);
    RUN_TEST(plist_resize_clamps_to_capacity);
    RUN_TEST(plist_insert_at_end_and_erase_shifts);
    RUN_TEST(plist_deserialize_clamps_oversized_file);
    RUN_TEST(plist_deserialize_discards_unsupported_legacy_shapes);
}
