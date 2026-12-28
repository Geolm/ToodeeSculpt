#include "../third_party/greatest.h"
#include <stdio.h>
#include "../src/system/palettes.h"

TEST palette_default_has_na16_entries(void)
{
    struct palette palette;
    palette_default(&palette);
    ASSERT_EQ(16, palette.num_entries);
    ASSERT_EQ_FMT(na16_light_grey, palette.entries[0], "%x");
    ASSERT_EQ_FMT(na16_dark_grey, palette.entries[1], "%x");
    ASSERT_EQ_FMT(na16_black, palette.entries[15], "%x");
    palette_free(&palette);
    ASSERT_EQ(0, palette.num_entries);
    ASSERT(palette.entries == NULL);
    PASS();
}

TEST palette_serialize_deserialize_round_trip(void)
{
    struct palette palette;
    palette_default(&palette);
    uint8_t buffer[1024];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    palette_serialize(&serializer, &palette);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);

    struct palette loaded;
    loaded.num_entries = 0;
    loaded.entries = NULL;
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    palette_deserialize(&serializer, &loaded);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT_EQ(palette.num_entries, loaded.num_entries);
    ASSERT_MEM_EQ(palette.entries, loaded.entries, sizeof(uint32_t) * palette.num_entries);
    palette_free(&loaded);
    palette_free(&palette);
    PASS();
}

TEST palette_deserialize_reallocates_when_count_changes(void)
{
    struct palette palette;
    palette_default(&palette);
    palette.entries[0] = 0x01020304u;
    uint8_t buffer[1024];
    serializer_context serializer;
    serializer_init(&serializer, buffer, sizeof(buffer));
    serializer_write_uint32_t(&serializer, 2);
    serializer_write_blob(&serializer, palette.entries, sizeof(uint32_t) * 2);
    serializer_init(&serializer, buffer, serializer_get_position(&serializer));
    palette_deserialize(&serializer, &palette);
    ASSERT(serializer_get_status(&serializer) == serializer_no_error);
    ASSERT_EQ(2, palette.num_entries);
    ASSERT_EQ_FMT(0x01020304u, palette.entries[0], "%x");
    palette_free(&palette);
    PASS();
}

TEST palette_load_from_hex_reads_entries(void)
{
    FILE* f = fopen("unit_test_palette.hex", "w");
    ASSERT(f != NULL);
    fputs("112233 ff00ff\n", f);
    fclose(f);
    struct palette palette;
    ASSERT(palette_load_from_hex("unit_test_palette.hex", &palette));
    ASSERT_EQ(2, palette.num_entries);
    ASSERT_EQ_FMT(0x332211u, palette.entries[0], "%x");
    ASSERT_EQ_FMT(0xff00ffu, palette.entries[1], "%x");
    palette_free(&palette);
    remove("unit_test_palette.hex");
    PASS();
}

TEST palette_load_from_hex_missing_file_fails(void)
{
    struct palette palette;
    ASSERT(!palette_load_from_hex("unit_test_no_such_palette.hex", &palette));
    PASS();
}

SUITE(palettes_suite)
{
    RUN_TEST(palette_default_has_na16_entries);
    RUN_TEST(palette_serialize_deserialize_round_trip);
    RUN_TEST(palette_deserialize_reallocates_when_count_changes);
    RUN_TEST(palette_load_from_hex_reads_entries);
    RUN_TEST(palette_load_from_hex_missing_file_fails);
}
