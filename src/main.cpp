#define SOKOL_METAL
#include "../third_party/sokol_app.h"

#include "App.h"
#include "system/log.h"
#include "renderer/renderer.h"

static App g_App;
static bool g_in_frame;

static void init(void)
{
    sapp_environment env = sapp_get_environment();
    log_info("screen resolution is %dx%d", sapp_width(), sapp_height());
    g_App.Init((void*)env.metal.device, (uint32_t)sapp_width(), (uint32_t)sapp_height());
}

static void frame(void)
{
    if (g_in_frame)
        return;

    g_in_frame = true;
    sapp_swapchain sc = sapp_acquire_swapchain();
    if (!sc.invalid)
        g_App.Update((void*)sc.metal.current_drawable);
    g_in_frame = false;
}

static void cleanup(void)
{
    g_App.Terminate();
}

static void event(const sapp_event* ev)
{
    if (g_in_frame)
        return;

    switch (ev->type)
    {
    case SAPP_EVENTTYPE_KEY_DOWN:
        if (ev->key_code == SAPP_KEYCODE_Q && ev->modifiers == SAPP_MODIFIER_SUPER)
            sapp_request_quit();
        g_App.OnKeyEvent((int)ev->key_code, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_KEY_UP:
        g_App.OnKeyEvent((int)ev->key_code, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_CHAR:
        g_App.OnChar(ev->char_code);
        break;
    case SAPP_EVENTTYPE_MOUSE_MOVE:
        g_App.OnMouseMove(renderer_framebuffer_to_canvas(g_App.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        break;
    case SAPP_EVENTTYPE_MOUSE_DOWN:
        g_App.OnMouseMove(renderer_framebuffer_to_canvas(g_App.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        g_App.OnMouseButton((int)ev->mouse_button, 1, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_UP:
        g_App.OnMouseMove(renderer_framebuffer_to_canvas(g_App.GetRenderer(), (vec2) {ev->mouse_x, ev->mouse_y}));
        g_App.OnMouseButton((int)ev->mouse_button, 0, ev->modifiers);
        break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL:
        g_App.OnMouseScroll(ev->scroll_x, ev->scroll_y);
        break;
    case SAPP_EVENTTYPE_RESIZED:
        g_App.OnWindowResize((uint32_t)ev->framebuffer_width, (uint32_t)ev->framebuffer_height);
        break;
    default:
        break;
    }
}

sapp_desc sokol_main(int argc, char* argv[])
{
    (void) argc;
    (void) argv;
    return (sapp_desc)
    {
        .width = (int)(RENDERER_CANVAS_WIDTH * 2.f / 3.f),
        .height = (int)(RENDERER_CANVAS_HEIGHT * 2.f / 3.f),
        .init_cb = init,
        .frame_cb = frame,
        .cleanup_cb = cleanup,
        .event_cb = event,
        .high_dpi = true,
        .srgb = true,
        .window_title = "ToodeeSculpt",
        .enable_clipboard = true,
        .clipboard_size = 1 << 20,
    };
}
