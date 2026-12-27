#include "../renderer/renderer.h"
#include "../system/undo.h"
#include "../system/palettes.h"
#include "../system/nfd.h"
#include "../../third_party/sokol_app.h"
#include "Editor.h"
#include "tds.h"

#define UNUSED_VARIABLE(a) (void)(a)

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Init(aabb zone, const char* folder_path)
{
    m_ExternalZone = m_Zone = zone;
    aabb_grow(&m_ExternalZone, vec2_splat(4.f));
    m_pUndoContext = undo_init(1<<18, 1<<8);
    m_PrimitiveEditor.Init(zone, m_pUndoContext);
    m_SnapToGrid = 0;
    m_ShowGrid = 0;
    m_GridSubdivision = 20.f;
    m_pFolderPath = folder_path;
    m_PopupOpen = false;
    m_CullingDebug = false;
    m_AABBDebug = false;
    m_LogLevel = 0;
    m_LogLevelCombo = 0;
    m_WindowDebugOpen = 0;
    m_pActiveEditor = &m_PrimitiveEditor;
    m_PrimitiveEditor.SetSnapToGrid(m_SnapToGrid != 0);
    m_PrimitiveEditor.SetGridSubdivision(m_GridSubdivision);
    m_PrimitiveEditor.SetAABBDebug(m_AABBDebug != 0);
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::OnKeyEvent(int key, int action, uint32_t mods)
{
    if (action != 1 || !(mods & SAPP_MODIFIER_SUPER))
        return;

    if (key == SAPP_KEYCODE_Z)
        Undo();

    if (key == SAPP_KEYCODE_BACKSPACE)
        Delete();

    if (key == SAPP_KEYCODE_C)
        Copy();

    if (key == SAPP_KEYCODE_V)
        Paste();

    if (key == SAPP_KEYCODE_G)
        m_ShowGrid = !m_ShowGrid;
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::OnMouseMove(vec2 pos)
{
    if (!m_PopupOpen)
        m_pActiveEditor->OnMouseMove(pos);
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::OnMouseButton(int button, int action, uint32_t mods)
{
    if (!m_PopupOpen)
        m_pActiveEditor->OnMouseButton(button, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Draw(struct renderer* gfx_context)
{
    if (!m_CullingDebug)
    {
        renderer_draw_aabb(gfx_context, m_ExternalZone, draw_color_rgba(0, 0, 0, 255));
        renderer_draw_aabb(gfx_context, m_Zone, 0xffffffffu);
        renderer_set_culling_debug(gfx_context, false);
    }
    else
        renderer_set_culling_debug(gfx_context, true);

    if (m_ShowGrid)
    {
        vec2 step = vec2_scale(m_Zone.max - m_Zone.min, 1.f / m_GridSubdivision);
        
        for(float x = m_Zone.min.x; x<m_Zone.max.x; x += step.x)
            renderer_draw_box(gfx_context, x, m_Zone.min.y, x+1, m_Zone.max.y, draw_color_with_alpha(na16_light_grey, 128));

        for(float y = m_Zone.min.y; y<m_Zone.max.y; y += step.y)
            renderer_draw_box(gfx_context, m_Zone.min.x, y, m_Zone.max.x, y+1, draw_color_with_alpha(na16_light_grey, 128));
    }

    m_pActiveEditor->Draw(gfx_context);
}

//----------------------------------------------------------------------------------------------------------------------------
float Editor::GetUndoBufferUsage()
{
    float buffer_usage, states_usage;
    undo_stats(m_pUndoContext, &buffer_usage, &states_usage);
    return buffer_usage;
}

//----------------------------------------------------------------------------------------------------------------------------
float Editor::GetUndoStatesUsage()
{
    float buffer_usage, states_usage;
    undo_stats(m_pUndoContext, &buffer_usage, &states_usage);
    return states_usage;
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Popup(const char* title, const char* message)
{
    String_View title_view = sv_from_cstr(title);
    String_View message_view = sv_from_cstr(message);
    if (title_view.count > POPUP_STRING_LENGTH)
        title_view.count = POPUP_STRING_LENGTH;
    if (message_view.count > POPUP_STRING_LENGTH)
        message_view.count = POPUP_STRING_LENGTH;
    memcpy(m_PopupTitle, title_view.data, title_view.count);
    m_PopupTitleLength = (uint32_t)title_view.count;
    memcpy(m_PopupMessage, message_view.data, message_view.count);
    m_PopupMessageLength = (uint32_t)message_view.count;
    log_info("%s : %s", title, message);
    m_PopupOpen = true;
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Save()
{
    nfdchar_t *save_path = NULL;
    nfdresult_t result = NFD_SaveDialog( "tds", m_pFolderPath, &save_path );
    if (result == NFD_OKAY)
    {
        // prepare the file in memory
        size_t length = TDS_FILE_MAXSIZE;
        void* buffer = malloc(length);
        serializer_context serializer;

        serializer_init(&serializer, buffer, length);
        serializer_write_uint32_t(&serializer, TDS_FOURCC);
        serializer_write_uint16_t(&serializer, TDS_MAJOR);
        serializer_write_uint16_t(&serializer, TDS_MINOR);
        m_PrimitiveEditor.Serialize(&serializer, tds_normalizion_support(TDS_MAJOR, TDS_MINOR));

        if (serializer_get_status(&serializer) == serializer_no_error)
        {
            FILE* f = fopen(save_path, "wb");
            if (f != NULL)
            {
                fwrite(serializer.buffer, serializer.position, 1, f);
                fclose(f);
            }
            else
                Popup("save failure", "the filename might be illegal or you don't have the write access for this folder");
        }
        else
            log_error("buffer too small, cannot save shape");

        free(buffer);
        free(save_path);
    }
    else if (result == NFD_ERROR)
        Popup("save failure", NFD_GetError());
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Load()
{
    nfdchar_t *load_path = NULL;
    nfdresult_t result = NFD_OpenDialog( "tds", NULL, &load_path);

    if (result == NFD_OKAY)
    {
        FILE* f = fopen(load_path, "rb");
        if (f != NULL)
        {
            log_info("opening file '%s'", load_path);
            fseek(f, 0L, SEEK_END);
            size_t file_length = ftell(f);
            fseek(f, 0L, SEEK_SET);

            // don't read too big file, probably not a TDS file
            if (file_length<TDS_FILE_MAXSIZE)
            {
                void* buffer = malloc(file_length);
                fread(buffer, file_length, 1, f);

                serializer_context serializer;
                serializer_init(&serializer, buffer, file_length);

                if (serializer_read_uint32_t(&serializer) == TDS_FOURCC)
                {
                    uint16_t major = serializer_read_uint16_t(&serializer);

                    // check only the major for compatibility
                    if (major == TDS_MAJOR)
                    {
                        // discard minor version
                        uint16_t minor = serializer_read_uint16_t(&serializer);
                        log_info("loading file version %d.%03d", major, minor);

                        m_PrimitiveEditor.Deserialize(&serializer, major, minor, tds_normalizion_support(major, minor));

                        if (serializer_get_status(&serializer) != serializer_no_error)
                            Popup("load failure", "unable to load primitives");
                        else
                            m_PrimitiveEditor.UndoSnapshot();
                    }
                    else
                        Popup("load failure", "file too old and not compatible");
                }
                else
                    Popup("load failure", "not a ToodeeSculpt file");

                free(buffer);
            }
            else
                Popup("load failure", "the file is too big to be loaded");

            fclose(f);
        }
        free(load_path);
    }
    else if (result == NFD_ERROR)
        Popup("load failure", NFD_GetError());
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Undo()
{
    m_pActiveEditor->Undo();
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Delete()
{
    m_pActiveEditor->Delete();
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::New()
{
    m_PrimitiveEditor.New();
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Copy()
{
    m_pActiveEditor->Copy();
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Paste()
{
    m_pActiveEditor->Paste();
}

//----------------------------------------------------------------------------------------------------------------------------
void Editor::Terminate()
{
    undo_terminate(m_pUndoContext);
    m_PrimitiveEditor.Terminate();
}

//----------------------------------------------------------------------------------------------------------------------------
#define EDITOR_CAST ((Editor*)editor)

#ifdef __cplusplus
extern "C" {
#endif

float editor_get_smooth_blend(void* editor) {return EDITOR_CAST->GetSmoothBlend();}
void editor_set_smooth_blend(void* editor, float value) {EDITOR_CAST->SetSmoothBlend(value);}
bool editor_get_global_outline(void* editor) {return EDITOR_CAST->GetGlobalOutline();}
void editor_set_global_outline(void* editor, bool enabled) {EDITOR_CAST->SetGlobalOutline(enabled);}
void editor_commit_scene(void* editor) {EDITOR_CAST->CommitScene();}
bool editor_is_idle(void* editor) {return EDITOR_CAST->IsIdle();}
bool editor_has_selection(void* editor) {return EDITOR_CAST->HasSelection();}
void editor_start_new_shape(void* editor, enum primitive_shape shape) {EDITOR_CAST->StartNewShape(shape);}
void editor_start_scale(void* editor) {EDITOR_CAST->StartScale();}
void editor_start_rotate(void* editor) {EDITOR_CAST->StartRotate();}
void editor_move_layer_up(void* editor) {EDITOR_CAST->MoveLayerUp();}
void editor_move_layer_down(void* editor) {EDITOR_CAST->MoveLayerDown();}

uint32_t editor_get_primitive_count(void* editor) {return EDITOR_CAST->GetPrimitiveCount();}
uint32_t editor_get_selected_index(void* editor) {return EDITOR_CAST->GetSelectedIndex();}
void editor_select_index(void* editor, uint32_t index) {EDITOR_CAST->SelectIndex(index);}
struct primitive* editor_get_selected_primitive(void* editor) {return EDITOR_CAST->GetSelectedPrimitive();}
void editor_commit_selected(void* editor) {EDITOR_CAST->CommitSelected();}

bool editor_get_snap_to_grid(void* editor) {return EDITOR_CAST->GetSnapToGrid();}
void editor_set_snap_to_grid(void* editor, bool enabled) {EDITOR_CAST->SetSnapToGrid(enabled);}
bool editor_get_show_grid(void* editor) {return EDITOR_CAST->GetShowGrid();}
void editor_set_show_grid(void* editor, bool enabled) {EDITOR_CAST->SetShowGrid(enabled);}
float editor_get_grid_subdivision(void* editor) {return EDITOR_CAST->GetGridSubdivision();}
void editor_set_grid_subdivision(void* editor, float value) {EDITOR_CAST->SetGridSubdivision(value);}
bool editor_get_culling_debug(void* editor) {return EDITOR_CAST->GetCullingDebug();}
void editor_set_culling_debug(void* editor, bool enabled) {EDITOR_CAST->SetCullingDebug(enabled);}
bool editor_get_aabb_debug(void* editor) {return EDITOR_CAST->GetAABBDebug();}
void editor_set_aabb_debug(void* editor, bool enabled) {EDITOR_CAST->SetAABBDebug(enabled);}
bool editor_is_debug_section_open(void* editor) {return EDITOR_CAST->IsDebugSectionOpen();}
void editor_set_debug_section_open(void* editor, bool enabled) {EDITOR_CAST->SetDebugSectionOpen(enabled);}

bool editor_is_popup_open(void* editor) {return EDITOR_CAST->IsPopupOpen();}
String_View editor_get_popup_title(void* editor) {return EDITOR_CAST->GetPopupTitle();}
String_View editor_get_popup_message(void* editor) {return EDITOR_CAST->GetPopupMessage();}
void editor_dismiss_popup(void* editor) {EDITOR_CAST->DismissPopup();}

float editor_get_undo_buffer_usage(void* editor) {return EDITOR_CAST->GetUndoBufferUsage();}
float editor_get_undo_states_usage(void* editor) {return EDITOR_CAST->GetUndoStatesUsage();}
uint32_t editor_get_undo_num_states(void* editor) {return EDITOR_CAST->GetUndoNumStates();}

void editor_new(void* editor) {EDITOR_CAST->New();}
void editor_load(void* editor) {EDITOR_CAST->Load();}
void editor_save(void* editor) {EDITOR_CAST->Save();}
void editor_export(void* editor) {EDITOR_CAST->Export();}
void editor_undo(void* editor) {EDITOR_CAST->Undo();}
void editor_delete(void* editor) {EDITOR_CAST->Delete();}
void editor_copy(void* editor) {EDITOR_CAST->Copy();}
void editor_paste(void* editor) {EDITOR_CAST->Paste();}

#ifdef __cplusplus
}
#endif
#undef EDITOR_CAST
