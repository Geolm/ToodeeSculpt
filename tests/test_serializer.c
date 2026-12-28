#include "../third_party/greatest.h"
#include <string.h>
#include "../src/system/serializer.h"

TEST serializer_round_trips_scalar_types(void)
{
    uint8_t buffer[128];
    serializer_context ctx;
    serializer_init(&ctx, buffer, sizeof(buffer));
    serializer_write_float(&ctx, 1.5f);
    serializer_write_uint8_t(&ctx, 0xab);
    serializer_write_uint16_t(&ctx, 0x1234);
    serializer_write_uint32_t(&ctx, 0xdeadbeefu);
    serializer_write_uint64_t(&ctx, 0x1122334455667788ull);
    serializer_write_int8_t(&ctx, -7);
    serializer_write_int16_t(&ctx, -1234);
    serializer_write_int64_t(&ctx, -1234567890123ll);
    serializer_write_size_t(&ctx, 12345);
    ASSERT(serializer_get_status(&ctx) == serializer_no_error);

    serializer_init(&ctx, buffer, serializer_get_position(&ctx));
    ASSERT(serializer_read_float(&ctx) == 1.5f);
    ASSERT(serializer_read_uint8_t(&ctx) == 0xab);
    ASSERT(serializer_read_uint16_t(&ctx) == 0x1234);
    ASSERT(serializer_read_uint32_t(&ctx) == 0xdeadbeefu);
    ASSERT(serializer_read_uint64_t(&ctx) == 0x1122334455667788ull);
    ASSERT(serializer_read_int8_t(&ctx) == -7);
    ASSERT(serializer_read_int16_t(&ctx) == -1234);
    ASSERT(serializer_read_int64_t(&ctx) == -1234567890123ll);
    ASSERT(serializer_read_size_t(&ctx) == 12345);
    ASSERT(serializer_get_status(&ctx) == serializer_no_error);
    ASSERT(serializer_get_position(&ctx) == 4 + 1 + 2 + 4 + 8 + 1 + 2 + 8 + sizeof(size_t));
    PASS();
}

TEST serializer_blob_round_trip(void)
{
    uint8_t buffer[64];
    const uint8_t data[5] = {1, 2, 3, 4, 5};
    uint8_t out[5] = {0, 0, 0, 0, 0};
    serializer_context ctx;
    serializer_init(&ctx, buffer, sizeof(buffer));
    serializer_write_blob(&ctx, data, sizeof(data));
    serializer_write_struct(&ctx, data[0]);
    ASSERT(serializer_get_status(&ctx) == serializer_no_error);
    serializer_init(&ctx, buffer, serializer_get_position(&ctx));
    serializer_read_blob(&ctx, out, sizeof(out));
    ASSERT_MEM_EQ(data, out, sizeof(data));
    uint8_t value = 0;
    serializer_read_struct(&ctx, value);
    ASSERT(value == 1);
    ASSERT(serializer_get_status(&ctx) == serializer_no_error);
    PASS();
}

TEST serializer_write_overflow_sets_error(void)
{
    uint8_t buffer[4];
    serializer_context ctx;
    serializer_init(&ctx, buffer, sizeof(buffer));
    serializer_write_uint32_t(&ctx, 0x11223344u);
    ASSERT(serializer_get_status(&ctx) == serializer_no_error);
    serializer_write_uint32_t(&ctx, 0x55667788u);
    ASSERT(serializer_get_status(&ctx) == serializer_write_error);
    ASSERT(serializer_get_position(&ctx) == 4);
    ASSERT(serializer_get_leftspace(&ctx) == 0);
    PASS();
}

TEST serializer_read_overflow_sets_error(void)
{
    uint8_t buffer[2] = {1, 2};
    serializer_context ctx;
    serializer_init(&ctx, buffer, sizeof(buffer));
    ASSERT(serializer_read_uint8_t(&ctx) == 1);
    ASSERT(serializer_read_uint32_t(&ctx) == 0);
    ASSERT(serializer_get_status(&ctx) == serializer_read_error);
    PASS();
}

SUITE(serializer_suite)
{
    RUN_TEST(serializer_round_trips_scalar_types);
    RUN_TEST(serializer_blob_round_trip);
    RUN_TEST(serializer_write_overflow_sets_error);
    RUN_TEST(serializer_read_overflow_sets_error);
}
