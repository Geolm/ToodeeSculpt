#include "App.h"
#include "../third_party/sokol_app.h"

#include "system/random.h"
#include "system/sokol_time.h"
#include "system/whereami.h"
#include <string.h>
#include "editor/Editor.h"
#include "renderer/renderer.h"
#include "ui/ui.h"
#include "ui/ui_chrome.h"
#include "ui/ui_internal.h"

#define UNUSED_VARIABLE(a) (void)(a)

//----------------------------------------------------------------------------------------------------------------------------
void App::Init(void* device, uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    if (!linear_init(&m_RendererAlloc, 256 * 1024))
    {
        log_fatal("failed to initialize the renderer allocator");
        exit(EXIT_FAILURE);
    }

    m_pRenderer = renderer_init(&m_RendererAlloc, device, framebuffer_width, framebuffer_height);
    if (m_pRenderer == nullptr)
    {
        log_fatal("failed to initialize the renderer");
        exit(EXIT_FAILURE);
    }
    InitUi();

    stm_setup();
    m_LastTime = m_StartTime = stm_now();
    m_AnimationTime = 0.f;

    RetrieveFolderPath();

    m_pEditor = new Editor;
    m_pEditor->Init((aabb) {.min = (vec2) {UI_LEFT_PANEL_WIDTH, UI_MENUBAR_HEIGHT + UI_ACTION_STRIP_HEIGHT},
                            .max = (vec2) {RENDERER_CANVAS_WIDTH - UI_RIGHT_PANEL_WIDTH, RENDERER_CANVAS_HEIGHT}}, m_pFolderPath);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::RetrieveFolderPath()
{
    size_t path_length = wai_getExecutablePath(NULL, 0, NULL);
    m_pFolderPath = (char*)malloc(path_length + 1);
    int dirname_length;
    wai_getExecutablePath(m_pFolderPath, (int)path_length, &dirname_length);
    m_pFolderPath[dirname_length] = '\0';
    log_info("folder path : %s", m_pFolderPath);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::InitUi()
{
    if (!linear_init(&m_UiAlloc, 8 * 1024 * 1024))
    {
        log_fatal("failed to initialize the ui allocator");
        exit(EXIT_FAILURE);
    }

    m_pUiContext = ui_init(&m_UiAlloc, m_pRenderer);
    if (m_pUiContext == nullptr)
    {
        log_fatal("failed to initialize the ui");
        exit(EXIT_FAILURE);
    }
    ui_bind_measure_function(m_pRenderer);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::Update(void* drawable)
{
    m_Time = (float)stm_sec(stm_since(m_StartTime));
    m_DeltaTime = (float) stm_sec(stm_laptime(&m_LastTime));
    m_AnimationTime += m_DeltaTime;

    while (m_AnimationTime>60.f)    // no animation lasts more than 60 seconds, so reset so we can keep float precision
        m_AnimationTime -= 60.f;

    renderer_begin_frame(m_pRenderer);
    m_pEditor->Draw(m_pRenderer);

    ui_update_pointer(m_pUiContext, m_MousePos.x, m_MousePos.y, m_MouseDown);
    ui_draw_chrome(m_pUiContext, m_DeltaTime, m_ScrollDelta.x, m_ScrollDelta.y, m_pEditor);
    m_ScrollDelta = (vec2) { 0.f, 0.f };

    renderer_end_frame(m_pRenderer);
    renderer_flush(m_pRenderer, drawable);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnKeyEvent(int key, int action, uint32_t mods)
{
    m_pEditor->OnKeyEvent(key, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnChar(uint32_t char_code)
{
    UNUSED_VARIABLE(char_code);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnWindowResize(uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    renderer_resize(m_pRenderer, framebuffer_width, framebuffer_height);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseMove(vec2 pos)
{
    m_MousePos = pos;
    m_pEditor->OnMouseMove(m_MousePos);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseButton(int button, int action, uint32_t mods)
{
    if (button == SAPP_MOUSEBUTTON_LEFT)
        m_MouseDown = (action == 1);

    m_pEditor->OnMouseButton(button, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseScroll(float scroll_x, float scroll_y)
{
    m_ScrollDelta.x += scroll_x;
    m_ScrollDelta.y += scroll_y;
}

//----------------------------------------------------------------------------------------------------------------------------
void App::Terminate()
{
    m_pEditor->Terminate();
    delete m_pEditor;
    renderer_terminate(m_pRenderer);
    linear_release(&m_RendererAlloc);
    linear_release(&m_UiAlloc);
    free(m_pFolderPath);
}
