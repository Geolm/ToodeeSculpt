#ifndef __SCRIPT_H__
#define __SCRIPT_H__

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "../editor/primitive.h"

enum script_step_type
{
    script_step_mouse_move,
    script_step_mouse_down,
    script_step_mouse_up,
    script_step_mouse_scroll,
    script_step_key_down,
    script_step_key_up,
    script_step_char,
    script_step_frame,
    script_step_screenshot,
    script_step_start_shape,
    script_step_select_index,
    script_step_set_smooth_blend,
    script_step_set_show_grid,
    script_step_set_snap_to_grid,
    script_step_undo,
    script_step_delete,
    script_step_copy,
    script_step_paste,
    script_step_new,
    script_step_start_scale,
    script_step_start_rotate,
    script_step_move_layer_up,
    script_step_move_layer_down,
    script_step_commit_scene
};

#define SCRIPT_MAX_STEPS (256)
#define SCRIPT_PATH_MAX (256)

struct script_step
{
    enum script_step_type type;
    float x;
    float y;
    int button;
    uint32_t mods;
    uint32_t key;
    uint32_t char_code;
    uint32_t count;
    float value;
    uint32_t index;
    enum primitive_shape shape;
    char path[SCRIPT_PATH_MAX];
};

#ifdef __cplusplus
extern "C" {
#endif

// Parses a script JSON document into a caller-provided step array.
// Returns false on any syntax or validation error.
bool script_parse(char* json, size_t length, struct script_step* steps, uint32_t* out_count);

#ifdef __cplusplus
}
#endif

#endif
