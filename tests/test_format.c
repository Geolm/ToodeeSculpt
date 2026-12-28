#include "../third_party/greatest.h"
#include <string.h>
#include "../src/system/format.h"

TEST format_formats_into_global_buffer(void)
{
    const char* result = format("hello %d", 42);
    ASSERT_STR_EQ("hello 42", result);
    const char* second = format("again");
    ASSERT_STR_EQ("again", second);
    PASS();
}

TEST string_buffer_bprintf_tracks_position(void)
{
    struct string_buffer b = string_buffer_init(64);
    ASSERT(b.buffer != NULL);
    ASSERT(b.size == 64);
    ASSERT(b.current == b.buffer);
    ASSERT(b.remaining == 64);
    bprintf(&b, "ab%d", 12);
    ASSERT_STRN_EQ("ab12", b.buffer, 4);
    ASSERT(b.current == b.buffer + 4);
    ASSERT(b.remaining == 60);
    bprintf(&b, "cd");
    ASSERT_STRN_EQ("ab12cd", b.buffer, 6);
    ASSERT(b.remaining == 58);
    string_buffer_terminate(&b);
    PASS();
}

SUITE(format_suite)
{
    RUN_TEST(format_formats_into_global_buffer);
    RUN_TEST(string_buffer_bprintf_tracks_position);
}
