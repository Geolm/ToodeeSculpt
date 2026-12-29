#include "../third_party/greatest.h"
#include "../src/ui/ui.h"
#include "../src/ui/ui_internal.h"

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

//----------------------------------------------------------------------------------------------------------------------------
TEST ui_toggle_options_shows_then_hides(void)
{
    struct linear_allocator alloc;
    ASSERT(linear_init(&alloc, 8 * 1024 * 1024));
    struct ui_context* ui = ui_init(&alloc, NULL);
    ASSERT(ui != NULL);

    ASSERT(ui->options_open == true);
    ui->menu_open = 1;
    ui_toggle_options(ui);
    ASSERT(ui->options_open == false);
    ASSERT(ui->menu_open == 0);
    ui_toggle_options(ui);
    ASSERT(ui->options_open == true);
    ASSERT(ui->menu_open == 0);

    ASSERT(linear_release(&alloc));
    PASS();
}

SUITE(ui_suite)
{
    RUN_TEST(ui_clay_color_packs_abgr);
    RUN_TEST(ui_init_creates_context);
    RUN_TEST(ui_pointer_edges_track_press_and_release);
    RUN_TEST(ui_toggle_options_shows_then_hides);
}
