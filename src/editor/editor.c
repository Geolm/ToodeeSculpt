#include "../renderer/renderer.h"
#include "../system/undo.h"
#include "../system/palettes.h"
#include "../system/nfd.h"
#include "../system/log.h"
#include "../../third_party/sokol_app.h"
#include "editor_api.h"
#include "tds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EDITOR_CAST ((struct editor*)editor)

//----------------------------------------------------------------------------------------------------------------------------
void editor_init(struct editor* self, aabb zone, const char* folder_path)
{
    memset(self, 0, sizeof(*self));
    self->m_ExternalZone = self->m_Zone = zone;
    aabb_grow(&self->m_ExternalZone, vec2_splat(4.f));
    self->m_pUndoContext = undo_init(1<<18, 1<<8);
    primitive_editor_init(&self->m_PrimitiveEditor, zone, self->m_pUndoContext);
    self->m_SnapToGrid = 0;
    self->m_ShowGrid = 0;
    self->m_GridSubdivision = 20.f;
    self->m_pFolderPath = folder_path;
    self->m_PopupOpen = false;
    self->m_CullingDebug = false;
    self->m_AABBDebug = false;
    self->m_LogLevel = 0;
    self->m_LogLevelCombo = 0;
    self->m_WindowDebugOpen = 0;
    primitive_editor_set_snap_to_grid(&self->m_PrimitiveEditor, self->m_SnapToGrid != 0);
    primitive_editor_set_grid_subdivision(&self->m_PrimitiveEditor, self->m_GridSubdivision);
    primitive_editor_set_aabb_debug(&self->m_PrimitiveEditor, self->m_AABBDebug != 0);
}

//----------------------------------------------------------------------------------------------------------------------------
void editor_on_key_event(struct editor* self, int key, int action, uint32_t mods)
{
    if (action != 1 || !(mods & SAPP_MODIFIER_SUPER))
        return;

    if (key == SAPP_KEYCODE_Z)
        primitive_editor_undo(&self->m_PrimitiveEditor);

    if (key == SAPP_KEYCODE_BACKSPACE)
        primitive_editor_delete(&self->m_PrimitiveEditor);

    if (key == SAPP_KEYCODE_C)
        primitive_editor_copy(&self->m_PrimitiveEditor);

    if (key == SAPP_KEYCODE_V)
        primitive_editor_paste(&self->m_PrimitiveEditor);

    if (key == SAPP_KEYCODE_G)
        self->m_ShowGrid = !self->m_ShowGrid;
}

//----------------------------------------------------------------------------------------------------------------------------
void editor_on_mouse_move(struct editor* self, vec2 pos)
{
    if (!self->m_PopupOpen)
        primitive_editor_on_mouse_move(&self->m_PrimitiveEditor, pos);
}

//----------------------------------------------------------------------------------------------------------------------------
void editor_on_mouse_button(struct editor* self, int button, int action, uint32_t mods)
{
    if (!self->m_PopupOpen)
        primitive_editor_on_mouse_button(&self->m_PrimitiveEditor, button, action, mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void editor_draw(struct editor* self, struct renderer* gfx_context)
{
    if (!self->m_CullingDebug)
    {
        renderer_draw_aabb(gfx_context, self->m_ExternalZone, draw_color_rgba(0, 0, 0, 255));
        renderer_draw_aabb(gfx_context, self->m_Zone, 0xffffffffu);
        renderer_set_culling_debug(gfx_context, false);
    }
    else
        renderer_set_culling_debug(gfx_context, true);

    if (self->m_ShowGrid)
    {
        vec2 step = vec2_scale(vec2_sub(self->m_Zone.max, self->m_Zone.min), 1.f / self->m_GridSubdivision);

        for(float x = self->m_Zone.min.x; x<self->m_Zone.max.x; x += step.x)
            renderer_draw_box(gfx_context, x, self->m_Zone.min.y, x+1, self->m_Zone.max.y, draw_color_with_alpha(na16_light_grey, 128));

        for(float y = self->m_Zone.min.y; y<self->m_Zone.max.y; y += step.y)
            renderer_draw_box(gfx_context, self->m_Zone.min.x, y, self->m_Zone.max.x, y+1, draw_color_with_alpha(na16_light_grey, 128));
    }

    primitive_editor_draw(&self->m_PrimitiveEditor, gfx_context);
}

//----------------------------------------------------------------------------------------------------------------------------
static void editor_popup(struct editor* self, const char* title, const char* message)
{
    String_View title_view = sv_from_cstr(title);
    String_View message_view = sv_from_cstr(message);
    if (title_view.count > POPUP_STRING_LENGTH)
        title_view.count = POPUP_STRING_LENGTH;
    if (message_view.count > POPUP_STRING_LENGTH)
        message_view.count = POPUP_STRING_LENGTH;
    memcpy(self->m_PopupTitle, title_view.data, title_view.count);
    self->m_PopupTitleLength = (uint32_t)title_view.count;
    memcpy(self->m_PopupMessage, message_view.data, message_view.count);
    self->m_PopupMessageLength = (uint32_t)message_view.count;
    log_info("%s : %s", title, message);
    self->m_PopupOpen = true;
}

//----------------------------------------------------------------------------------------------------------------------------
static void editor_save_dialog(struct editor* self)
{
    nfdchar_t *save_path = NULL;
    nfdresult_t result = NFD_SaveDialog( "tds", self->m_pFolderPath, &save_path );
    if (result == NFD_OKAY)
    {
        size_t length = TDS_FILE_MAXSIZE;
        void* buffer = malloc(length);
        serializer_context serializer;

        serializer_init(&serializer, buffer, length);
        serializer_write_uint32_t(&serializer, TDS_FOURCC);
        serializer_write_uint16_t(&serializer, TDS_MAJOR);
        serializer_write_uint16_t(&serializer, TDS_MINOR);
        primitive_editor_serialize(&self->m_PrimitiveEditor, &serializer, tds_normalizion_support(TDS_MAJOR, TDS_MINOR));

        if (serializer_get_status(&serializer) == serializer_no_error)
        {
            FILE* f = fopen(save_path, "wb");
            if (f != NULL)
            {
                fwrite(serializer.buffer, serializer.position, 1, f);
                fclose(f);
            }
            else
                editor_popup(self, "save failure", "the filename might be illegal or you don't have the write access for this folder");
        }
        else
            log_error("buffer too small, cannot save shape");

        free(buffer);
        free(save_path);
    }
    else if (result == NFD_ERROR)
        editor_popup(self, "save failure", NFD_GetError());
}

//----------------------------------------------------------------------------------------------------------------------------
static void editor_load_dialog(struct editor* self)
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

            if (file_length<TDS_FILE_MAXSIZE)
            {
                void* buffer = malloc(file_length);
                fread(buffer, file_length, 1, f);

                serializer_context serializer;
                serializer_init(&serializer, buffer, file_length);

                if (serializer_read_uint32_t(&serializer) == TDS_FOURCC)
                {
                    uint16_t major = serializer_read_uint16_t(&serializer);

                    if (major == TDS_MAJOR)
                    {
                        uint16_t minor = serializer_read_uint16_t(&serializer);
                        log_info("loading file version %d.%03d", major, minor);

                        primitive_editor_deserialize(&self->m_PrimitiveEditor, &serializer, major, minor, tds_normalizion_support(major, minor));

                        if (serializer_get_status(&serializer) != serializer_no_error)
                            editor_popup(self, "load failure", "unable to load primitives");
                        else
                            primitive_editor_undo_snapshot(&self->m_PrimitiveEditor);
                    }
                    else
                        editor_popup(self, "load failure", "file too old and not compatible");
                }
                else
                    editor_popup(self, "load failure", "not a ToodeeSculpt file");

                free(buffer);
            }
            else
                editor_popup(self, "load failure", "the file is too big to be loaded");

            fclose(f);
        }
        free(load_path);
    }
    else if (result == NFD_ERROR)
        editor_popup(self, "load failure", NFD_GetError());
}

//----------------------------------------------------------------------------------------------------------------------------
void editor_terminate(struct editor* self)
{
    undo_terminate(self->m_pUndoContext);
    primitive_editor_terminate(&self->m_PrimitiveEditor);
}

//----------------------------------------------------------------------------------------------------------------------------
float editor_get_smooth_blend(void* editor) {return primitive_editor_get_smooth_blend(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_set_smooth_blend(void* editor, float value) {primitive_editor_set_smooth_blend(&EDITOR_CAST->m_PrimitiveEditor, value);}
bool editor_get_global_outline(void* editor) {return primitive_editor_get_global_outline(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_set_global_outline(void* editor, bool enabled) {primitive_editor_set_global_outline(&EDITOR_CAST->m_PrimitiveEditor, enabled);}
void editor_commit_scene(void* editor) {primitive_editor_undo_snapshot(&EDITOR_CAST->m_PrimitiveEditor);}
bool editor_is_idle(void* editor) {return primitive_editor_is_idle(&EDITOR_CAST->m_PrimitiveEditor);}
bool editor_has_selection(void* editor) {return primitive_editor_has_selection(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_start_new_shape(void* editor, enum primitive_shape shape) {primitive_editor_start_new_shape(&EDITOR_CAST->m_PrimitiveEditor, shape);}
void editor_start_scale(void* editor) {primitive_editor_start_scale(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_start_rotate(void* editor) {primitive_editor_start_rotate(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_move_layer_up(void* editor) {primitive_editor_move_layer_up(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_move_layer_down(void* editor) {primitive_editor_move_layer_down(&EDITOR_CAST->m_PrimitiveEditor);}

uint32_t editor_get_primitive_count(void* editor) {(void)editor; return primitive_editor_get_primitive_count();}
uint32_t editor_get_selected_index(void* editor) {return primitive_editor_get_selected_index(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_select_index(void* editor, uint32_t index) {primitive_editor_select_index(&EDITOR_CAST->m_PrimitiveEditor, index);}
struct primitive* editor_get_selected_primitive(void* editor) {return primitive_editor_get_selected_primitive(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_commit_selected(void* editor) {primitive_editor_commit_selected(&EDITOR_CAST->m_PrimitiveEditor);}

bool editor_get_snap_to_grid(void* editor) {return EDITOR_CAST->m_SnapToGrid != 0;}
void editor_set_snap_to_grid(void* editor, bool enabled)
{
    EDITOR_CAST->m_SnapToGrid = enabled ? 1 : 0;
    primitive_editor_set_snap_to_grid(&EDITOR_CAST->m_PrimitiveEditor, enabled);
}
bool editor_get_show_grid(void* editor) {return EDITOR_CAST->m_ShowGrid != 0;}
void editor_set_show_grid(void* editor, bool enabled) {EDITOR_CAST->m_ShowGrid = enabled ? 1 : 0;}
float editor_get_grid_subdivision(void* editor) {return EDITOR_CAST->m_GridSubdivision;}
void editor_set_grid_subdivision(void* editor, float value)
{
    EDITOR_CAST->m_GridSubdivision = value;
    primitive_editor_set_grid_subdivision(&EDITOR_CAST->m_PrimitiveEditor, value);
}
bool editor_get_culling_debug(void* editor) {return EDITOR_CAST->m_CullingDebug != 0;}
void editor_set_culling_debug(void* editor, bool enabled) {EDITOR_CAST->m_CullingDebug = enabled ? 1 : 0;}
bool editor_get_aabb_debug(void* editor) {return EDITOR_CAST->m_AABBDebug != 0;}
void editor_set_aabb_debug(void* editor, bool enabled)
{
    EDITOR_CAST->m_AABBDebug = enabled ? 1 : 0;
    primitive_editor_set_aabb_debug(&EDITOR_CAST->m_PrimitiveEditor, enabled);
}
bool editor_is_debug_section_open(void* editor) {return EDITOR_CAST->m_WindowDebugOpen == 1;}
void editor_set_debug_section_open(void* editor, bool enabled) {EDITOR_CAST->m_WindowDebugOpen = enabled ? 1 : 0;}

bool editor_is_popup_open(void* editor) {return EDITOR_CAST->m_PopupOpen;}
String_View editor_get_popup_title(void* editor) {return sv_from_parts(EDITOR_CAST->m_PopupTitle, EDITOR_CAST->m_PopupTitleLength);}
String_View editor_get_popup_message(void* editor) {return sv_from_parts(EDITOR_CAST->m_PopupMessage, EDITOR_CAST->m_PopupMessageLength);}
void editor_dismiss_popup(void* editor) {EDITOR_CAST->m_PopupOpen = false;}

float editor_get_undo_buffer_usage(void* editor)
{
    float buffer_usage, states_usage;
    undo_stats(EDITOR_CAST->m_pUndoContext, &buffer_usage, &states_usage);
    return buffer_usage;
}
float editor_get_undo_states_usage(void* editor)
{
    float buffer_usage, states_usage;
    undo_stats(EDITOR_CAST->m_pUndoContext, &buffer_usage, &states_usage);
    return states_usage;
}
uint32_t editor_get_undo_num_states(void* editor) {return undo_get_num_states(EDITOR_CAST->m_pUndoContext);}

void editor_new(void* editor) {primitive_editor_new(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_load(void* editor) {editor_load_dialog(EDITOR_CAST);}
void editor_save(void* editor) {editor_save_dialog(EDITOR_CAST);}
void editor_export(void* editor) {primitive_editor_export(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_undo(void* editor) {primitive_editor_undo(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_delete(void* editor) {primitive_editor_delete(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_copy(void* editor) {primitive_editor_copy(&EDITOR_CAST->m_PrimitiveEditor);}
void editor_paste(void* editor) {primitive_editor_paste(&EDITOR_CAST->m_PrimitiveEditor);}
