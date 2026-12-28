#include "../third_party/greatest.h"
#include <stdio.h>
#include <string.h>
#include "../src/system/file_buffer.h"

TEST read_file_missing_returns_false(void)
{
    char buffer[32];
    size_t size = 0;
    ASSERT(!read_file("unit_test_no_such_file.bin", buffer, sizeof(buffer), &size));
    PASS();
}

TEST read_file_round_trips_contents(void)
{
    FILE* f = fopen("unit_test_round_trip.bin", "wb");
    ASSERT(f != NULL);
    fwrite("round-trip", 1, 10, f);
    fclose(f);
    char buffer[32];
    size_t size = 0;
    ASSERT(read_file("unit_test_round_trip.bin", buffer, sizeof(buffer), &size));
    ASSERT_EQ(10, size);
    ASSERT_MEM_EQ("round-trip", buffer, 10);
    remove("unit_test_round_trip.bin");
    PASS();
}

TEST read_file_rejects_oversized_file(void)
{
    FILE* f = fopen("unit_test_oversized.bin", "wb");
    ASSERT(f != NULL);
    fwrite("round-trip", 1, 10, f);
    fclose(f);
    char buffer[4];
    size_t size = 0;
    ASSERT(!read_file("unit_test_oversized.bin", buffer, sizeof(buffer), &size));
    remove("unit_test_oversized.bin");
    PASS();
}

SUITE(file_buffer_suite)
{
    RUN_TEST(read_file_missing_returns_false);
    RUN_TEST(read_file_round_trips_contents);
    RUN_TEST(read_file_rejects_oversized_file);
}
