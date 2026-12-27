#pragma once

struct ui_context;
class Editor;
struct renderer;

#include "system/vec2.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "../third_party/vmem.h"
#ifdef __cplusplus
}
#endif

class App
{
public:
    void Init(void* device, uint32_t framebuffer_width, uint32_t framebuffer_height);
    void Update(void* drawable);
    void Terminate();

    void OnKeyEvent(int key, int action, uint32_t mods);
    void OnChar(uint32_t char_code);
    void OnWindowResize(uint32_t framebuffer_width, uint32_t framebuffer_height);
    void OnMouseMove(vec2 pos);
    void OnMouseButton(int button, int action, uint32_t mods);
    void OnMouseScroll(float scroll_x, float scroll_y);

    struct renderer* GetRenderer() { return m_pRenderer; }

private:
    void InitUi();
    void RetrieveFolderPath();

private:
    struct linear_allocator m_RendererAlloc;
    struct linear_allocator m_UiAlloc;
    renderer* m_pRenderer {nullptr};
    ui_context* m_pUiContext {nullptr};
    vec2 m_MousePos {0.f, 0.f};
    bool m_MouseDown {false};
    vec2 m_ScrollDelta {0.f, 0.f};
    uint64_t m_StartTime;
    uint64_t m_LastTime;
    float m_Time;
    float m_DeltaTime;
    float m_AnimationTime;
    char* m_pFolderPath {nullptr};

    Editor* m_pEditor;
};
