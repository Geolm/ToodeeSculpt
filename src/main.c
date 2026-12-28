#define SOKOL_METAL
#include "../third_party/sokol_app.h"

#include "app.h"
#include "headless/headless.h"
#include "system/log.h"
#include "renderer/renderer.h"

#include <stdlib.h>
#include <string.h>

#include "../third_party/vmem.h"

struct app_context
{
    struct linear_allocator alloc;
    struct app app;
    bool in_frame;
};

//-----------------------------------------------------------------------------------------------------------------------------
static void init_userdata(void* user_data)
{
    struct app_context* context = (struct app_context*) user_data;
    sapp_environment env = sapp_get_environment();
    log_info("screen resolution is %dx%d", sapp_width(), sapp_height());
    app_init(&context->app, (void*)env.metal.device, (uint32_t)sapp_width(), (uint32_t)sapp_height());
}

//-----------------------------------------------------------------------------------------------------------------------------
static void frame_userdata(void* user_data)
{
    struct app_context* context = (struct app_context*) user_data;
    if (context->in_frame)
        return;

    context->in_frame = true;
    sapp_swapchain sc = sapp_acquire_swapchain();
    if (!sc.invalid)
        app_update(&context->app, (void*)sc.metal.current_drawable);
    context->in_frame = false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void cleanup_userdata(void* user_data)
{
    struct app_context* context = (struct app_context*) user_data;
    app_terminate(&context->app);
    linear_release(&context->alloc);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void event_userdata(const sapp_event* ev, void* user_data)
{
    struct app_context* context = (struct app_context*) user_data;
    if (context->in_frame)
        return;

    switch (ev->type)
    {
    case SAPP_EVENTTYPE_KEY_DOWN:
        if (ev->key_code == SAPP_KEYCODE_Q && ev->modifiers == SAPP_MODIFIER_SUPER)
            sapp_request_quit();
        app_on_key_event(&context->app, (int)ev->key_code, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_KEY_UP:
        app_on_key_event(&context->app, (int)ev->key_code, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_CHAR:
        app_on_char(&context->app, ev->char_code);
        break;
    case SAPP_EVENTTYPE_MOUSE_MOVE:
        app_on_mouse_move(&context->app, renderer_framebuffer_to_canvas(app_get_renderer(&context->app), (vec2) {ev->mouse_x, ev->mouse_y}));
        break;
    case SAPP_EVENTTYPE_MOUSE_DOWN:
        app_on_mouse_move(&context->app, renderer_framebuffer_to_canvas(app_get_renderer(&context->app), (vec2) {ev->mouse_x, ev->mouse_y}));
        app_on_mouse_button(&context->app, (int)ev->mouse_button, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_UP:
        app_on_mouse_move(&context->app, renderer_framebuffer_to_canvas(app_get_renderer(&context->app), (vec2) {ev->mouse_x, ev->mouse_y}));
        app_on_mouse_button(&context->app, (int)ev->mouse_button, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL:
        app_on_mouse_scroll(&context->app, ev->scroll_x, ev->scroll_y);
        break;
    case SAPP_EVENTTYPE_RESIZED:
        app_on_window_resize(&context->app, (uint32_t)ev->framebuffer_width, (uint32_t)ev->framebuffer_height);
        break;
    default:
        break;
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
sapp_desc sokol_main(int argc, char* argv[])
{
    for(int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-headless") == 0)
            exit(headless_run(argc, argv));
    }

    struct linear_allocator arena;
    if (!linear_init(&arena, 64 * 1024))
        exit(EXIT_FAILURE);

    struct app_context* context = (struct app_context*) linear_alloc(&arena, sizeof(struct app_context));
    if (context == NULL)
        exit(EXIT_FAILURE);

    memset(context, 0, sizeof(*context));
    context->alloc = arena;

    return (sapp_desc)
    {
        .width = (int)(RENDERER_CANVAS_WIDTH * 2.f / 3.f),
        .height = (int)(RENDERER_CANVAS_HEIGHT * 2.f / 3.f),
        .user_data = context,
        .init_userdata_cb = init_userdata,
        .frame_userdata_cb = frame_userdata,
        .cleanup_userdata_cb = cleanup_userdata,
        .event_userdata_cb = event_userdata,
        .high_dpi = true,
        .srgb = true,
        .window_title = "ToodeeSculpt",
        .enable_clipboard = true,
        .clipboard_size = 1 << 20,
    };
}
