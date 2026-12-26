#include "App.h"
#include "../third_party/sokol_app.h"

#include "system/random.h"
#include "system/microui.h"
#include "system/color.h"
#include "system/sokol_time.h"
#include "system/palettes.h"
#include "system/format.h"
#include "system/whereami.h"
#include <string.h>
#include "editor/Editor.h"
#include "icons.h"
#include "renderer/renderer.h"

#define UNUSED_VARIABLE(a) (void)(a)

static inline draw_color from_mu_color(mu_Color color) {return draw_color_rgba(color.r, color.g, color.b, color.a);}
static int gui_text_width(mu_Font font, const char *text, int len)
{
    UNUSED_VARIABLE(font);
    if (len == -1)
        len = (int)strlen(text);
    return len * 15;
}

static int gui_text_height(mu_Font font)
{
    UNUSED_VARIABLE(font);
    return 22;
}

static inline mu_Color to_mu_color(uint32_t packed_color) 
{
    mu_Color result;
    result.a = (packed_color>>24)&0xff;
    result.b = (packed_color>>16)&0xff;
    result.g = (packed_color>>8)&0xff;
    result.r = packed_color&0xff;
    return result;
}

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
    InitGui();

    stm_setup();
    m_LastTime = m_StartTime = stm_now();
    m_AnimationTime = 0.f;

    RetrieveFolderPath();

    m_pEditor = new Editor;
    m_pEditor->Init((aabb) {.min = (vec2) {510.f, 100.f}, .max = (vec2) {1410.f, 1000.f}}, m_pFolderPath);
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
void App::InitGui()
{
    m_pGuiContext = (mu_Context*) malloc(sizeof(mu_Context));
    mu_init(m_pGuiContext);

    m_pGuiContext->text_width = gui_text_width;
    m_pGuiContext->text_height = gui_text_height;

    hueshift_ramp_desc ramp = 
    {
        .hue = 216.0f,
        .saturation = 0.65f,
        .value = 0.25f,
        .hue_shift = -200.f,
        .saturation_shift = -0.65f,
        .value_shift = .75f
    };

    for(uint32_t i=0; i<MU_COLOR_MAX; ++i)
        m_pGuiContext->style->colors[i] = to_mu_color(hueshift_ramp(&ramp, float(m_pGuiContext->style->colors[i].r) / 255.f, 0.9f));

    m_pGuiContext->style->colors[MU_COLOR_TEXT] = to_mu_color(0xffffffff);
    m_pGuiContext->style->colors[MU_COLOR_TITLETEXT] = to_mu_color(0xffffffff);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::DrawGui()
{

    mu_Command *cmd = NULL;
    while (mu_next_command(m_pGuiContext, &cmd))
    {
        float x0 = (float)cmd->rect.rect.x;
        float y0 = (float)cmd->rect.rect.y;
        float x1 = x0 + (float)cmd->rect.rect.w;
        float y1 = y0 + (float)cmd->rect.rect.h;

        switch (cmd->type) 
        {
        case MU_COMMAND_TEXT:
        {
            renderer_draw_text(m_pRenderer, (float)cmd->text.pos.x, (float)cmd->text.pos.y, cmd->text.str, from_mu_color(cmd->text.color));
            break;
        }
        case MU_COMMAND_RECT:
        {
            renderer_draw_box(m_pRenderer, x0, y0, x1, y1, from_mu_color(cmd->rect.color));
            break;
        }
        case MU_COMMAND_CLIP :
        {
            renderer_set_cliprect(m_pRenderer, (float)cmd->rect.rect.x, (float)cmd->rect.rect.y,
                                  (float)(cmd->rect.rect.x + cmd->rect.rect.w), (float)(cmd->rect.rect.y + cmd->rect.rect.h));
            break;
        }
        case MU_COMMAND_ICON :
        {
            draw_color primary_color = from_mu_color(cmd->icon.color);
            draw_color secondary_color = from_mu_color(m_pGuiContext->style->colors[MU_COLOR_BASE]);
            aabb box = (aabb){.min = (vec2) {(float)cmd->icon.rect.x, (float)cmd->icon.rect.y},
                              .max = (vec2) {(float)(cmd->icon.rect.x + cmd->icon.rect.w), (float)(cmd->icon.rect.y + cmd->icon.rect.h)}};

            bool mouse_over = rect_overlaps_vec2(cmd->icon.rect, m_pGuiContext->mouse_pos);
            switch(cmd->icon.id)
            {
                case MU_ICON_CLOSE : DrawIcon(m_pRenderer, box, ICON_CLOSE, na16_red, na16_dark_brown, 0.f);break;
                default: DrawIcon(m_pRenderer, box, (enum icon_type) cmd->icon.id, primary_color, secondary_color, mouse_over ? m_AnimationTime : 0.f);break;
            }
            break;
        }
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void App::Update(void* drawable)
{
    m_Time = (float)stm_sec(stm_since(m_StartTime));
    m_DeltaTime = (float) stm_sec(stm_laptime(&m_LastTime));
    m_AnimationTime += m_DeltaTime;

    while (m_AnimationTime>60.f)    // no animation lasts more than 60 seconds, so reset so we can keep float precision
        m_AnimationTime -= 60.f;

    mu_begin(m_pGuiContext);
    renderer_begin_frame(m_pRenderer);
    m_pEditor->Draw(m_pRenderer);
    m_pEditor->UserInterface(m_pGuiContext);

    // debug interface
    if (m_pEditor->IsDebugWindowOpen() && mu_begin_window_ex(m_pGuiContext, "Debug", mu_rect(1550, 500, 300, 400), MU_OPT_NOCLOSE))
    {
        if (mu_header_ex(m_pGuiContext, "Time", MU_OPT_EXPANDED))
        {
            mu_layout_row(m_pGuiContext, 2, (int[]) { 150, -1 }, 0);
            mu_text(m_pGuiContext, "deltatime");
            mu_text(m_pGuiContext, format("%3.2f ms", m_DeltaTime*1000.f));
            mu_text(m_pGuiContext, "time");
            mu_text(m_pGuiContext, format("%3.2f s", m_Time));
        }

        renderer_debug_interface(m_pRenderer, m_pGuiContext);
        m_pEditor->DebugInterface(m_pGuiContext);
        mu_end_window(m_pGuiContext);
    }

    mu_end(m_pGuiContext);
    DrawGui();

    renderer_end_frame(m_pRenderer);
    renderer_flush(m_pRenderer, drawable);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnKeyEvent(int key, int action, uint32_t mods)
{
    int ui_key = 0;
    if (key == SAPP_KEYCODE_BACKSPACE)
        ui_key |= MU_KEY_BACKSPACE;

    if (key == SAPP_KEYCODE_ENTER)
        ui_key |= MU_KEY_RETURN;

    if (key == SAPP_KEYCODE_LEFT_SHIFT || key == SAPP_KEYCODE_RIGHT_SHIFT)
        ui_key |= MU_KEY_SHIFT;

    if (key == SAPP_KEYCODE_LEFT_CONTROL || key == SAPP_KEYCODE_RIGHT_CONTROL)
        ui_key |= MU_KEY_CTRL;

    if (key == SAPP_KEYCODE_LEFT_ALT || key == SAPP_KEYCODE_RIGHT_ALT)
        ui_key |= MU_KEY_ALT;

    if (action == 1)
        mu_input_keydown(m_pGuiContext, ui_key);

    if (action == 0)
        mu_input_keyup(m_pGuiContext, ui_key);

    m_pEditor->OnKeyEvent(key, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnChar(uint32_t char_code)
{
    if (char_code < 0x20 || char_code > 0x10ffff)
        return;

    char text[5];
    if (char_code < 0x80)
    {
        text[0] = (char)char_code;
        text[1] = 0;
    }
    else if (char_code < 0x800)
    {
        text[0] = (char)(0xc0 | (char_code >> 6));
        text[1] = (char)(0x80 | (char_code & 0x3f));
        text[2] = 0;
    }
    else if (char_code < 0x10000)
    {
        text[0] = (char)(0xe0 | (char_code >> 12));
        text[1] = (char)(0x80 | ((char_code >> 6) & 0x3f));
        text[2] = (char)(0x80 | (char_code & 0x3f));
        text[3] = 0;
    }
    else
    {
        text[0] = (char)(0xf0 | (char_code >> 18));
        text[1] = (char)(0x80 | ((char_code >> 12) & 0x3f));
        text[2] = (char)(0x80 | ((char_code >> 6) & 0x3f));
        text[3] = (char)(0x80 | (char_code & 0x3f));
        text[4] = 0;
    }

    mu_input_text(m_pGuiContext, text);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnWindowResize(uint32_t framebuffer_width, uint32_t framebuffer_height)
{
    renderer_resize(m_pRenderer, framebuffer_width, framebuffer_height);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseMove(vec2 pos)
{
    mu_input_mousemove(m_pGuiContext, (int)pos.x, (int)pos.y);
    m_MousePos = pos;
    m_pEditor->OnMouseMove(m_MousePos);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseButton(int button, int action, uint32_t mods)
{
    int mu_button = 0;
    switch(button)
    {
    case SAPP_MOUSEBUTTON_LEFT : mu_button = MU_MOUSE_LEFT; break;
    case SAPP_MOUSEBUTTON_MIDDLE : mu_button = MU_MOUSE_MIDDLE; break;
    case SAPP_MOUSEBUTTON_RIGHT : mu_button = MU_MOUSE_RIGHT; break;
    }

    if (action == 1)
        mu_input_mousedown(m_pGuiContext, (int)m_MousePos.x, (int)m_MousePos.y, mu_button);
    else if (action == 0)
        mu_input_mouseup(m_pGuiContext, (int)m_MousePos.x, (int)m_MousePos.y, mu_button);

    m_pEditor->OnMouseButton(button, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::OnMouseScroll(float scroll_x, float scroll_y)
{
    mu_input_scroll(m_pGuiContext, (int)scroll_x, (int)scroll_y);
}

//----------------------------------------------------------------------------------------------------------------------------
void App::Terminate()
{
    m_pEditor->Terminate();
    delete m_pEditor;
    renderer_terminate(m_pRenderer);
    linear_release(&m_RendererAlloc);
    free(m_pGuiContext);
    free(m_pFolderPath);
}
