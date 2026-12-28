#include "../third_party/greatest.h"
#include "../src/system/psmooth.h"

TEST psmooth_init_is_zero(void)
{
    struct psmooth ctx;
    psmooth_init(&ctx);
    ASSERT(ctx.current_index == 0);
    ASSERT_IN_RANGE(0.f, psmooth_average(&ctx), 0.f);
    PASS();
}

TEST psmooth_constant_input_averages_to_constant(void)
{
    struct psmooth ctx;
    psmooth_init(&ctx);
    for(uint32_t i = 0; i < PSMOOTH_NUM_VALUES; ++i)
        psmooth_push(&ctx, 1.f);
    ASSERT_IN_RANGE(1.f, psmooth_average(&ctx), 1e-6f);
    PASS();
}

TEST psmooth_single_push_uses_last_weight(void)
{
    struct psmooth ctx;
    psmooth_init(&ctx);
    psmooth_push(&ctx, 1.f);
    ASSERT_IN_RANGE(92378.f / 262144.f, psmooth_average(&ctx), 1e-6f);
    PASS();
}

TEST psmooth_wraps_index(void)
{
    struct psmooth ctx;
    psmooth_init(&ctx);
    for(uint32_t i = 0; i < PSMOOTH_NUM_VALUES * 2; ++i)
        psmooth_push(&ctx, 2.f);
    ASSERT(ctx.current_index == 0);
    ASSERT_IN_RANGE(2.f, psmooth_average(&ctx), 1e-6f);
    PASS();
}

SUITE(psmooth_suite)
{
    RUN_TEST(psmooth_init_is_zero);
    RUN_TEST(psmooth_constant_input_averages_to_constant);
    RUN_TEST(psmooth_single_push_uses_last_weight);
    RUN_TEST(psmooth_wraps_index);
}
