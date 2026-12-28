#ifndef __EDITOR_API__H__
#define __EDITOR_API__H__

#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
#define SVDEF extern "C"
#endif
#include "../../third_party/sv.h"
#include "primitive_editor.h"

#define POPUP_STRING_LENGTH (2048)

struct editor
{
    struct primitive_editor m_PrimitiveEditor;
    aabb m_Zone;
    aabb m_ExternalZone;
    struct undo_context* m_pUndoContext;

    int m_SnapToGrid;
    int m_ShowGrid;
    float m_GridSubdivision;
    int m_CullingDebug;
    int m_AABBDebug;
    int m_LogLevel;
    int m_LogLevelCombo;
    int m_WindowDebugOpen;

    const char* m_pFolderPath;

    bool m_PopupOpen;
    char m_PopupTitle[POPUP_STRING_LENGTH];
    uint32_t m_PopupTitleLength;
    char m_PopupMessage[POPUP_STRING_LENGTH];
    uint32_t m_PopupMessageLength;
};

#ifdef __cplusplus
extern "C" {
#endif

void editor_init(struct editor* self, aabb zone, const char* folder_path);
void editor_terminate(struct editor* self);
void editor_draw(struct editor* self, struct renderer* context);
void editor_on_key_event(struct editor* self, int key, int action, uint32_t mods);
void editor_on_mouse_move(struct editor* self, vec2 pos);
void editor_on_mouse_button(struct editor* self, int button, int action, uint32_t mods);

float editor_get_smooth_blend(void* editor);
void editor_set_smooth_blend(void* editor, float value);
bool editor_get_global_outline(void* editor);
void editor_set_global_outline(void* editor, bool enabled);
void editor_commit_scene(void* editor);
bool editor_is_idle(void* editor);
bool editor_has_selection(void* editor);
void editor_start_new_shape(void* editor, enum primitive_shape shape);
void editor_start_scale(void* editor);
void editor_start_rotate(void* editor);
void editor_move_layer_up(void* editor);
void editor_move_layer_down(void* editor);

uint32_t editor_get_primitive_count(void* editor);
uint32_t editor_get_selected_index(void* editor);
void editor_select_index(void* editor, uint32_t index);
struct primitive* editor_get_selected_primitive(void* editor);
void editor_commit_selected(void* editor);

bool editor_get_snap_to_grid(void* editor);
void editor_set_snap_to_grid(void* editor, bool enabled);
bool editor_get_show_grid(void* editor);
void editor_set_show_grid(void* editor, bool enabled);
float editor_get_grid_subdivision(void* editor);
void editor_set_grid_subdivision(void* editor, float value);
bool editor_get_culling_debug(void* editor);
void editor_set_culling_debug(void* editor, bool enabled);
bool editor_get_aabb_debug(void* editor);
void editor_set_aabb_debug(void* editor, bool enabled);
bool editor_is_debug_section_open(void* editor);
void editor_set_debug_section_open(void* editor, bool enabled);

bool editor_is_popup_open(void* editor);
String_View editor_get_popup_title(void* editor);
String_View editor_get_popup_message(void* editor);
void editor_dismiss_popup(void* editor);

float editor_get_undo_buffer_usage(void* editor);
float editor_get_undo_states_usage(void* editor);
uint32_t editor_get_undo_num_states(void* editor);

void editor_new(void* editor);
void editor_load(void* editor);
void editor_save(void* editor);
void editor_export(void* editor);
void editor_undo(void* editor);
void editor_delete(void* editor);
void editor_copy(void* editor);
void editor_paste(void* editor);

#ifdef __cplusplus
}
#endif

#endif
