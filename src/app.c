#include "app.h"
#include "../third_party/sokol_app.h"

#include "system/random.h"
#include "system/sokol_time.h"
#include "system/whereami.h"
#include "system/log.h"
#include <stdlib.h>
#include <string.h>
#include "renderer/renderer.h"
#include "ui/ui.h"
#include "ui/ui_chrome.h"
#include "ui/ui_internal.h"

#define UNUSED_VARIABLE(a) (void)(a)

static void app_init_ui(struct app* self);
static void app_retrieve_folder_path(struct app* self);

//----------------------------------------------------------------------------------------------------------------------------
void app_init(struct app* self, void* device, uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    memset(self, 0, sizeof(*self));
    if (!linear_init(&self->m_RendererAlloc, 256 * 1024))
    {
        log_fatal("failed to initialize the renderer allocator");
        exit(EXIT_FAILURE);
    }

    self->m_pRenderer = renderer_init(&self->m_RendererAlloc, device, framebuffer_width, framebuffer_height);
    if (self->m_pRenderer == NULL)
    {
        log_fatal("failed to initialize the renderer");
        exit(EXIT_FAILURE);
    }
    app_init_ui(self);

    stm_setup();
    self->m_LastTime = self->m_StartTime = stm_now();
    self->m_AnimationTime = 0.f;

    app_retrieve_folder_path(self);

    editor_init(&self->m_Editor, (aabb) {.min = (vec2) {UI_LEFT_PANEL_WIDTH, UI_MENUBAR_HEIGHT + UI_ACTION_STRIP_HEIGHT},
                             .max = (vec2) {RENDERER_CANVAS_WIDTH - UI_RIGHT_PANEL_WIDTH, RENDERER_CANVAS_HEIGHT}}, self->m_pFolderPath);
}

//----------------------------------------------------------------------------------------------------------------------------
static void app_retrieve_folder_path(struct app* self)
{
    size_t path_length = wai_getExecutablePath(NULL, 0, NULL);
    self->m_pFolderPath = (char*)malloc(path_length + 1);
    int dirname_length;
    wai_getExecutablePath(self->m_pFolderPath, (int)path_length, &dirname_length);
    self->m_pFolderPath[dirname_length] = '\0';
    log_info("folder path : %s", self->m_pFolderPath);
}

//----------------------------------------------------------------------------------------------------------------------------
static void app_init_ui(struct app* self)
{
    if (!linear_init(&self->m_UiAlloc, 8 * 1024 * 1024))
    {
        log_fatal("failed to initialize the ui allocator");
        exit(EXIT_FAILURE);
    }

    self->m_pUiContext = ui_init(&self->m_UiAlloc, self->m_pRenderer);
    if (self->m_pUiContext == NULL)
    {
        log_fatal("failed to initialize the ui");
        exit(EXIT_FAILURE);
    }
    ui_bind_measure_function(self->m_pRenderer);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_update(struct app* self, void* drawable)
{
    self->m_Time = (float)stm_sec(stm_since(self->m_StartTime));
    self->m_DeltaTime = (float) stm_sec(stm_laptime(&self->m_LastTime));
    app_update_delta(self, drawable, self->m_DeltaTime, NULL);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_update_delta(struct app* self, void* drawable, float delta_time, uint8_t* screenshot_pixels)
{
    self->m_DeltaTime = delta_time;
    self->m_AnimationTime += self->m_DeltaTime;

    while (self->m_AnimationTime>60.f)
        self->m_AnimationTime -= 60.f;

    renderer_begin_frame(self->m_pRenderer);
    editor_draw(&self->m_Editor, self->m_pRenderer);

    ui_update_pointer(self->m_pUiContext, self->m_MousePos.x, self->m_MousePos.y, self->m_MouseDown);
    ui_draw_chrome(self->m_pUiContext, self->m_DeltaTime, self->m_ScrollDelta.x, self->m_ScrollDelta.y, &self->m_Editor);
    self->m_ScrollDelta = (vec2) { 0.f, 0.f };

    renderer_end_frame(self->m_pRenderer);
    if (screenshot_pixels != NULL)
        renderer_take_screenshot(self->m_pRenderer, screenshot_pixels);
    renderer_flush(self->m_pRenderer, drawable);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_key_event(struct app* self, int key, int action, uint32_t mods)
{
    editor_on_key_event(&self->m_Editor, key, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_char(struct app* self, uint32_t char_code)
{
    UNUSED_VARIABLE(self);
    UNUSED_VARIABLE(char_code);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_window_resize(struct app* self, uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    renderer_resize(self->m_pRenderer, framebuffer_width, framebuffer_height);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_mouse_move(struct app* self, vec2 pos)
{
    self->m_MousePos = pos;
    editor_on_mouse_move(&self->m_Editor, self->m_MousePos);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_mouse_button(struct app* self, int button, int action, uint32_t mods)
{
    if (button == SAPP_MOUSEBUTTON_LEFT)
        self->m_MouseDown = (action == 1);

    editor_on_mouse_button(&self->m_Editor, button, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void app_on_mouse_scroll(struct app* self, float scroll_x, float scroll_y)
{
    self->m_ScrollDelta.x += scroll_x;
    self->m_ScrollDelta.y += scroll_y;
}

//----------------------------------------------------------------------------------------------------------------------------
struct renderer* app_get_renderer(struct app* self)
{
    return self->m_pRenderer;
}

//----------------------------------------------------------------------------------------------------------------------------
void app_terminate(struct app* self)
{
    editor_terminate(&self->m_Editor);
    renderer_terminate(self->m_pRenderer);
    linear_release(&self->m_RendererAlloc);
    linear_release(&self->m_UiAlloc);
    free(self->m_pFolderPath);
}
