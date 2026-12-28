#define SJ_IMPL
#include "script.h"
#include "../../third_party/sj.h"
#include "../../third_party/sokol_app.h"
#include "../system/log.h"

#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

//-----------------------------------------------------------------------------------------------------------------------------
static bool string_equals(sj_Value value, const char* expected)
{
    size_t length = (size_t)(value.end - value.start);
    size_t expected_length = strlen(expected);
    return length == expected_length && memcmp(value.start, expected, length) == 0;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool copy_string(sj_Value value, char* out, size_t capacity)
{
    size_t length = (size_t)(value.end - value.start);
    if (length >= capacity)
        return false;
    memcpy(out, value.start, length);
    out[length] = '\0';
    return true;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_float_value(sj_Value value, float* out)
{
    char buffer[32];
    if (!copy_string(value, buffer, sizeof(buffer)))
        return false;
    *out = strtof(buffer, NULL);
    return true;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_uint_value(sj_Value value, uint32_t* out)
{
    char buffer[32];
    if (!copy_string(value, buffer, sizeof(buffer)))
        return false;
    *out = (uint32_t)strtoul(buffer, NULL, 10);
    return true;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_button_name(const char* name, int* out)
{
    if (strcmp(name, "left") == 0)
    {
        *out = SAPP_MOUSEBUTTON_LEFT;
        return true;
    }
    if (strcmp(name, "right") == 0)
    {
        *out = SAPP_MOUSEBUTTON_RIGHT;
        return true;
    }
    if (strcmp(name, "middle") == 0)
    {
        *out = SAPP_MOUSEBUTTON_MIDDLE;
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_mod_name(const char* name, uint32_t* out)
{
    if (strcmp(name, "super") == 0)
    {
        *out = SAPP_MODIFIER_SUPER;
        return true;
    }
    if (strcmp(name, "ctrl") == 0)
    {
        *out = SAPP_MODIFIER_CTRL;
        return true;
    }
    if (strcmp(name, "shift") == 0)
    {
        *out = SAPP_MODIFIER_SHIFT;
        return true;
    }
    if (strcmp(name, "alt") == 0)
    {
        *out = SAPP_MODIFIER_ALT;
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_key_name(const char* name, uint32_t* out)
{
    if (strcmp(name, "z") == 0)
    {
        *out = SAPP_KEYCODE_Z;
        return true;
    }
    if (strcmp(name, "backspace") == 0)
    {
        *out = SAPP_KEYCODE_BACKSPACE;
        return true;
    }
    if (strcmp(name, "c") == 0)
    {
        *out = SAPP_KEYCODE_C;
        return true;
    }
    if (strcmp(name, "v") == 0)
    {
        *out = SAPP_KEYCODE_V;
        return true;
    }
    if (strcmp(name, "g") == 0)
    {
        *out = SAPP_KEYCODE_G;
        return true;
    }
    if (strcmp(name, "q") == 0)
    {
        *out = SAPP_KEYCODE_Q;
        return true;
    }
    if (strcmp(name, "space") == 0)
    {
        *out = SAPP_KEYCODE_SPACE;
        return true;
    }
    if (strcmp(name, "escape") == 0)
    {
        *out = SAPP_KEYCODE_ESCAPE;
        return true;
    }
    if (strcmp(name, "enter") == 0)
    {
        *out = SAPP_KEYCODE_ENTER;
        return true;
    }
    if (strcmp(name, "up") == 0)
    {
        *out = SAPP_KEYCODE_UP;
        return true;
    }
    if (strcmp(name, "down") == 0)
    {
        *out = SAPP_KEYCODE_DOWN;
        return true;
    }
    if (strcmp(name, "left") == 0)
    {
        *out = SAPP_KEYCODE_LEFT;
        return true;
    }
    if (strcmp(name, "right") == 0)
    {
        *out = SAPP_KEYCODE_RIGHT;
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_shape_name(const char* name, enum primitive_shape* out)
{
    if (strcmp(name, "disc") == 0)
    {
        *out = shape_disc;
        return true;
    }
    if (strcmp(name, "box") == 0)
    {
        *out = shape_oriented_box;
        return true;
    }
    if (strcmp(name, "ellipse") == 0)
    {
        *out = shape_oriented_ellipse;
        return true;
    }
    if (strcmp(name, "triangle") == 0)
    {
        *out = shape_triangle;
        return true;
    }
    if (strcmp(name, "pie") == 0)
    {
        *out = shape_pie;
        return true;
    }
    if (strcmp(name, "arc") == 0)
    {
        *out = shape_arc;
        return true;
    }
    if (strcmp(name, "spline") == 0)
    {
        *out = shape_spline;
        return true;
    }
    if (strcmp(name, "trapezoid") == 0)
    {
        *out = shape_trapezoid;
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_step_type(const char* name, enum script_step_type* out)
{
    if (strcmp(name, "mouse_move") == 0)
    {
        *out = script_step_mouse_move;
        return true;
    }
    if (strcmp(name, "mouse_down") == 0)
    {
        *out = script_step_mouse_down;
        return true;
    }
    if (strcmp(name, "mouse_up") == 0)
    {
        *out = script_step_mouse_up;
        return true;
    }
    if (strcmp(name, "mouse_scroll") == 0)
    {
        *out = script_step_mouse_scroll;
        return true;
    }
    if (strcmp(name, "key_down") == 0)
    {
        *out = script_step_key_down;
        return true;
    }
    if (strcmp(name, "key_up") == 0)
    {
        *out = script_step_key_up;
        return true;
    }
    if (strcmp(name, "char") == 0)
    {
        *out = script_step_char;
        return true;
    }
    if (strcmp(name, "frame") == 0)
    {
        *out = script_step_frame;
        return true;
    }
    if (strcmp(name, "screenshot") == 0)
    {
        *out = script_step_screenshot;
        return true;
    }
    if (strcmp(name, "start_shape") == 0)
    {
        *out = script_step_start_shape;
        return true;
    }
    if (strcmp(name, "select_index") == 0)
    {
        *out = script_step_select_index;
        return true;
    }
    if (strcmp(name, "set_smooth_blend") == 0)
    {
        *out = script_step_set_smooth_blend;
        return true;
    }
    if (strcmp(name, "set_show_grid") == 0)
    {
        *out = script_step_set_show_grid;
        return true;
    }
    if (strcmp(name, "set_snap_to_grid") == 0)
    {
        *out = script_step_set_snap_to_grid;
        return true;
    }
    if (strcmp(name, "undo") == 0)
    {
        *out = script_step_undo;
        return true;
    }
    if (strcmp(name, "delete") == 0)
    {
        *out = script_step_delete;
        return true;
    }
    if (strcmp(name, "copy") == 0)
    {
        *out = script_step_copy;
        return true;
    }
    if (strcmp(name, "paste") == 0)
    {
        *out = script_step_paste;
        return true;
    }
    if (strcmp(name, "new") == 0)
    {
        *out = script_step_new;
        return true;
    }
    if (strcmp(name, "start_scale") == 0)
    {
        *out = script_step_start_scale;
        return true;
    }
    if (strcmp(name, "start_rotate") == 0)
    {
        *out = script_step_start_rotate;
        return true;
    }
    if (strcmp(name, "move_layer_up") == 0)
    {
        *out = script_step_move_layer_up;
        return true;
    }
    if (strcmp(name, "move_layer_down") == 0)
    {
        *out = script_step_move_layer_down;
        return true;
    }
    if (strcmp(name, "commit_scene") == 0)
    {
        *out = script_step_commit_scene;
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool parse_step(sj_Reader* reader, sj_Value step_value, struct script_step* out)
{
    memset(out, 0, sizeof(*out));
    out->button = SAPP_MOUSEBUTTON_LEFT;
    out->count = 1;
    out->shape = shape_invalid;
    out->type = script_step_mouse_move;
    bool have_type = false;
    bool have_shape = false;
    bool have_path = false;
    bool have_value = false;
    bool have_index = false;
    sj_Value key, value;
    while (sj_iter_object(reader, step_value, &key, &value))
    {
        if (key.type != SJ_STRING)
            return false;
        if (string_equals(key, "type"))
        {
            char name[32];
            if (value.type != SJ_STRING || !copy_string(value, name, sizeof(name)) || !parse_step_type(name, &out->type))
            {
                log_error("script: invalid step type");
                return false;
            }
            have_type = true;
        }
        else if (string_equals(key, "x"))
        {
            if (value.type != SJ_NUMBER || !parse_float_value(value, &out->x))
                return false;
        }
        else if (string_equals(key, "y"))
        {
            if (value.type != SJ_NUMBER || !parse_float_value(value, &out->y))
                return false;
        }
        else if (string_equals(key, "button"))
        {
            char name[16];
            if (value.type != SJ_STRING || !copy_string(value, name, sizeof(name)) || !parse_button_name(name, &out->button))
            {
                log_error("script: invalid button name");
                return false;
            }
        }
        else if (string_equals(key, "mods"))
        {
            if (value.type != SJ_ARRAY)
                return false;
            sj_Value mod;
            while (sj_iter_array(reader, value, &mod))
            {
                char name[16];
                uint32_t mask;
                if (mod.type != SJ_STRING || !copy_string(mod, name, sizeof(name)) || !parse_mod_name(name, &mask))
                {
                    log_error("script: invalid modifier name");
                    return false;
                }
                out->mods |= mask;
            }
            if (reader->error != NULL)
                return false;
        }
        else if (string_equals(key, "key"))
        {
            char name[16];
            if (value.type != SJ_STRING || !copy_string(value, name, sizeof(name)) || !parse_key_name(name, &out->key))
            {
                log_error("script: invalid key name");
                return false;
            }
        }
        else if (string_equals(key, "char"))
        {
            if (value.type != SJ_NUMBER || !parse_uint_value(value, &out->char_code))
                return false;
        }
        else if (string_equals(key, "count"))
        {
            if (value.type != SJ_NUMBER || !parse_uint_value(value, &out->count))
                return false;
        }
        else if (string_equals(key, "value"))
        {
            if (value.type != SJ_NUMBER || !parse_float_value(value, &out->value))
                return false;
            have_value = true;
        }
        else if (string_equals(key, "index"))
        {
            if (value.type != SJ_NUMBER || !parse_uint_value(value, &out->index))
                return false;
            have_index = true;
        }
        else if (string_equals(key, "shape"))
        {
            char name[16];
            if (value.type != SJ_STRING || !copy_string(value, name, sizeof(name)) || !parse_shape_name(name, &out->shape))
            {
                log_error("script: invalid shape name");
                return false;
            }
            have_shape = true;
        }
        else if (string_equals(key, "path"))
        {
            if (value.type != SJ_STRING || !copy_string(value, out->path, sizeof(out->path)))
                return false;
            have_path = true;
        }
    }
    if (reader->error != NULL)
        return false;
    if (!have_type)
    {
        log_error("script: step without type");
        return false;
    }
    if (out->type == script_step_start_shape && !have_shape)
    {
        log_error("script: start_shape without shape");
        return false;
    }
    if (out->type == script_step_screenshot && !have_path)
    {
        log_error("script: screenshot without path");
        return false;
    }
    if (out->type == script_step_set_smooth_blend && !have_value)
    {
        log_error("script: set_smooth_blend without value");
        return false;
    }
    if (out->type == script_step_select_index && !have_index)
    {
        log_error("script: select_index without index");
        return false;
    }
    return true;
}

//-----------------------------------------------------------------------------------------------------------------------------
bool script_parse(char* json, size_t length, struct script_step* steps, uint32_t* out_count)
{
    *out_count = 0;
    sj_Reader reader = sj_reader(json, length);
    sj_Value root = sj_read(&reader);
    if (root.type != SJ_OBJECT)
    {
        log_error("script: root must be an object");
        return false;
    }
    sj_Value key, value;
    while (sj_iter_object(&reader, root, &key, &value))
    {
        if (key.type != SJ_STRING)
            return false;
        if (string_equals(key, "steps"))
        {
            if (value.type != SJ_ARRAY)
            {
                log_error("script: steps must be an array");
                return false;
            }
            sj_Value element;
            while (sj_iter_array(&reader, value, &element))
            {
                if (element.type != SJ_OBJECT)
                {
                    log_error("script: step must be an object");
                    return false;
                }
                if (*out_count >= SCRIPT_MAX_STEPS)
                {
                    log_error("script: too many steps");
                    return false;
                }
                if (!parse_step(&reader, element, &steps[*out_count]))
                    return false;
                (*out_count)++;
            }
            if (reader.error != NULL)
                return false;
        }
    }
    if (reader.error != NULL)
    {
        log_error("script: parse error: %s", reader.error);
        return false;
    }
    return true;
}
