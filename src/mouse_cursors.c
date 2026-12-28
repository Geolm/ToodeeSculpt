#include "mouse_cursors.h"
#include "../third_party/sokol_app.h"

#include <assert.h>

//----------------------------------------------------------------------------------------------------------------------------
void mouse_cursor_set(enum mouse_cursor_type cursor)
{
    sapp_mouse_cursor sokol_cursor = SAPP_MOUSECURSOR_DEFAULT;
    switch (cursor)
    {
    case mouse_cursor_arrow: sokol_cursor = SAPP_MOUSECURSOR_ARROW; break;
    case mouse_cursor_ibeam: sokol_cursor = SAPP_MOUSECURSOR_IBEAM; break;
    case mouse_cursor_crosshair: sokol_cursor = SAPP_MOUSECURSOR_CROSSHAIR; break;
    case mouse_cursor_hand: sokol_cursor = SAPP_MOUSECURSOR_POINTING_HAND; break;
    case mouse_cursor_hresize: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_EW; break;
    case mouse_cursor_vresize: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_NS; break;
    case mouse_cursor_resize_all: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_ALL; break;
    default: assert(false); break;
    }
    sapp_set_mouse_cursor(sokol_cursor);
}

//----------------------------------------------------------------------------------------------------------------------------
void mouse_cursor_default(void)
{
    sapp_set_mouse_cursor(SAPP_MOUSECURSOR_DEFAULT);
}
