#include "../third_party/greatest.h"
#include <stdbool.h>
#include <string.h>
#include "../src/system/undo.h"

static bool snapshot_bytes(struct undo_context* ctx, const char* data, size_t size)
{
    size_t max_size;
    void* buffer = undo_begin_snapshot(ctx, &max_size);
    if (buffer == NULL || max_size < size)
        return false;
    memcpy(buffer, data, size);
    undo_end_snapshot(ctx, buffer, size);
    return true;
}

TEST undo_restores_previous_state(void)
{
    struct undo_context* ctx = undo_init(64, 4);
    ASSERT(ctx != NULL);
    ASSERT_EQ(0, undo_get_num_states(ctx));
    ASSERT(snapshot_bytes(ctx, "first", 5));
    ASSERT(snapshot_bytes(ctx, "second", 6));
    ASSERT_EQ(2, undo_get_num_states(ctx));
    size_t out_size = 0;
    void* restored = undo_undo(ctx, &out_size);
    ASSERT(restored != NULL);
    ASSERT_EQ(5, out_size);
    ASSERT_MEM_EQ("first", restored, 5);
    ASSERT_EQ(1, undo_get_num_states(ctx));
    ASSERT(undo_undo(ctx, &out_size) == NULL);
    undo_terminate(ctx);
    PASS();
}

TEST undo_stats_report_usage(void)
{
    struct undo_context* ctx = undo_init(16, 2);
    ASSERT(snapshot_bytes(ctx, "0123456789abcdef", 16));
    float buffer_usage = 0.f;
    float states_usage = 0.f;
    undo_stats(ctx, &buffer_usage, &states_usage);
    ASSERT_IN_RANGE(100.f, buffer_usage, 1e-5f);
    ASSERT_IN_RANGE(50.f, states_usage, 1e-5f);
    undo_terminate(ctx);
    PASS();
}

TEST undo_grows_buffer_when_full(void)
{
    struct undo_context* ctx = undo_init(16, 4);
    ASSERT(snapshot_bytes(ctx, "0123456789abcdef", 16));
    size_t max_size = 0;
    void* buffer = undo_begin_snapshot(ctx, &max_size);
    ASSERT(buffer != NULL);
    ASSERT(max_size >= 16);
    undo_end_snapshot(ctx, buffer, 4);
    ASSERT_EQ(2, undo_get_num_states(ctx));
    undo_terminate(ctx);
    PASS();
}

TEST undo_grows_state_array_when_full(void)
{
    struct undo_context* ctx = undo_init(1024, 2);
    ASSERT(snapshot_bytes(ctx, "a", 1));
    ASSERT(snapshot_bytes(ctx, "b", 1));
    ASSERT(snapshot_bytes(ctx, "c", 1));
    ASSERT_EQ(3, undo_get_num_states(ctx));
    undo_terminate(ctx);
    PASS();
}

SUITE(undo_suite)
{
    RUN_TEST(undo_restores_previous_state);
    RUN_TEST(undo_stats_report_usage);
    RUN_TEST(undo_grows_buffer_when_full);
    RUN_TEST(undo_grows_state_array_when_full);
}
