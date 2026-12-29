#ifndef __UI_INTERNAL__H__
#define __UI_INTERNAL__H__

#include "../../third_party/clay.h"
#include <stdbool.h>


struct renderer;

// Clay stores only a pointer and length for text, so formatted strings must live until
// Clay_EndLayout(); these frame-scoped buffers (reset each frame) hold them.
#define UI_TEXT_BUFFER_COUNT (16)
#define UI_TEXT_BUFFER_SIZE (32)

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
    bool options_open;
    char text_buffers[UI_TEXT_BUFFER_COUNT][UI_TEXT_BUFFER_SIZE];
    uint32_t text_buffer_next;
};

void ui_toggle_options(struct ui_context* ui);
void ui_bind_measure_function(struct renderer* renderer);
void ui_render_commands(struct renderer* renderer, Clay_RenderCommandArray commands);


#endif
