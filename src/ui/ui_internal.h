#ifndef __UI_INTERNAL__H__
#define __UI_INTERNAL__H__

#include "../../third_party/clay.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct renderer;

struct ui_context
{
    struct renderer* renderer;
    float pointer_x;
    float pointer_y;
    bool pointer_down;
    bool pointer_pressed_this_frame;
    bool pointer_released_this_frame;
    uint32_t slider_drag_id;
    bool slider_dragging;
    // 0 = none, 1 = File, 2 = Edit; the menu section is a fixed row under the action strip
    uint32_t menu_open;
};

void ui_bind_measure_function(struct renderer* renderer);
void ui_render_commands(struct renderer* renderer, Clay_RenderCommandArray commands);

#ifdef __cplusplus
}
#endif

#endif
