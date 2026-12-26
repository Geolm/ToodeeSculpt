#pragma once

struct mu_Context;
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
    void InitGui();
    void RetrieveFolderPath();
    void DrawGui();

private:
    struct linear_allocator m_RendererAlloc;
    renderer* m_pRenderer {nullptr};
    mu_Context* m_pGuiContext {nullptr};
    vec2 m_MousePos;
    uint64_t m_StartTime;
    uint64_t m_LastTime;
    float m_Time;
    float m_DeltaTime;
    float m_AnimationTime;
    char* m_pFolderPath {nullptr};

    Editor* m_pEditor;
};
