#ifndef __APP_H__
#define __APP_H__

#include <stdbool.h>
#include <stdint.h>
#include "system/vec2.h"
#include "editor/editor_api.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "../third_party/vmem.h"
#ifdef __cplusplus
}
#endif

struct ui_context;
struct renderer;

struct app
{
    struct linear_allocator m_RendererAlloc;
    struct linear_allocator m_UiAlloc;
    struct renderer* m_pRenderer;
    struct ui_context* m_pUiContext;
    vec2 m_MousePos;
    bool m_MouseDown;
    vec2 m_ScrollDelta;
    uint64_t m_StartTime;
    uint64_t m_LastTime;
    float m_Time;
    float m_DeltaTime;
    float m_AnimationTime;
    char* m_pFolderPath;
    struct editor m_Editor;
};

#ifdef __cplusplus
extern "C" {
#endif

void app_init(struct app* self, void* device, uint32_t framebuffer_width, uint32_t framebuffer_height);
void app_update(struct app* self, void* drawable);
// Renders one frame with an explicit delta time. When screenshot_pixels is non-NULL the frame is
// captured into it (framebuffer_width * framebuffer_height * 4 BGRA bytes) before flushing.
void app_update_delta(struct app* self, void* drawable, float delta_time, uint8_t* screenshot_pixels);
void app_terminate(struct app* self);
void app_on_key_event(struct app* self, int key, int action, uint32_t mods);
void app_on_char(struct app* self, uint32_t char_code);
void app_on_window_resize(struct app* self, uint32_t framebuffer_width, uint32_t framebuffer_height);
void app_on_mouse_move(struct app* self, vec2 pos);
void app_on_mouse_button(struct app* self, int button, int action, uint32_t mods);
void app_on_mouse_scroll(struct app* self, float scroll_x, float scroll_y);
struct renderer* app_get_renderer(struct app* self);

#ifdef __cplusplus
}
#endif

#endif
