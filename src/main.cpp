#define SOKOL_METAL
#include "../third_party/sokol_app.h"

#include "App.h"
#include "system/log.h"
#include "renderer/renderer.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "../third_party/vmem.h"
#ifdef __cplusplus
}
#endif

#include <stdlib.h>

struct app_context
{
    struct linear_allocator alloc;
    App app;
    bool in_frame {false};
};

//-----------------------------------------------------------------------------------------------------------------------------
static void init_userdata(void* user_data)
{
    app_context* context = (app_context*) user_data;
    sapp_environment env = sapp_get_environment();
    log_info("screen resolution is %dx%d", sapp_width(), sapp_height());
    context->app.Init((void*)env.metal.device, (uint32_t)sapp_width(), (uint32_t)sapp_height());
}

//-----------------------------------------------------------------------------------------------------------------------------
static void frame_userdata(void* user_data)
{
    app_context* context = (app_context*) user_data;
    if (context->in_frame)
        return;

    context->in_frame = true;
    sapp_swapchain sc = sapp_acquire_swapchain();
    if (!sc.invalid)
        context->app.Update((void*)sc.metal.current_drawable);
    context->in_frame = false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void cleanup_userdata(void* user_data)
{
    app_context* context = (app_context*) user_data;
    context->app.Terminate();
    linear_release(&context->alloc);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void event_userdata(const sapp_event* ev, void* user_data)
{
    app_context* context = (app_context*) user_data;
    if (context->in_frame)
        return;

    switch (ev->type)
    {
    case SAPP_EVENTTYPE_KEY_DOWN:
        if (ev->key_code == SAPP_KEYCODE_Q && ev->modifiers == SAPP_MODIFIER_SUPER)
            sapp_request_quit();
        context->app.OnKeyEvent((int)ev->key_code, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_KEY_UP:
        context->app.OnKeyEvent((int)ev->key_code, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_CHAR:
        context->app.OnChar(ev->char_code);
        break;
    case SAPP_EVENTTYPE_MOUSE_MOVE:
        context->app.OnMouseMove(renderer_framebuffer_to_canvas(context->app.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        break;
    case SAPP_EVENTTYPE_MOUSE_DOWN:
        context->app.OnMouseMove(renderer_framebuffer_to_canvas(context->app.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        context->app.OnMouseButton((int)ev->mouse_button, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_UP:
        context->app.OnMouseMove(renderer_framebuffer_to_canvas(context->app.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        context->app.OnMouseButton((int)ev->mouse_button, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL:
        context->app.OnMouseScroll(ev->scroll_x, ev->scroll_y);
        break;
    case SAPP_EVENTTYPE_RESIZED:
        context->app.OnWindowResize((uint32_t)ev->framebuffer_width, (uint32_t)ev->framebuffer_height);
        break;
    default:
        break;
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
sapp_desc sokol_main(int argc, char* argv[])
{
    (void) argc;
    (void) argv;

    struct linear_allocator arena;
    if (!linear_init(&arena, 64 * 1024))
        exit(EXIT_FAILURE);

    app_context* context = (app_context*) linear_alloc(&arena, sizeof(app_context));
    if (context == nullptr)
        exit(EXIT_FAILURE);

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
