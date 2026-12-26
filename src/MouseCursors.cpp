#include "MouseCursors.h"
#include "../third_party/sokol_app.h"

#include <assert.h>

//----------------------------------------------------------------------------------------------------------------------------
void MouseCursors::Set(CursorType cursor)
{
    sapp_mouse_cursor sokol_cursor = SAPP_MOUSECURSOR_DEFAULT;
    switch (cursor)
    {
    case Arrow: sokol_cursor = SAPP_MOUSECURSOR_ARROW; break;
    case IBeam: sokol_cursor = SAPP_MOUSECURSOR_IBEAM; break;
    case CrossHair: sokol_cursor = SAPP_MOUSECURSOR_CROSSHAIR; break;
    case Hand: sokol_cursor = SAPP_MOUSECURSOR_POINTING_HAND; break;
    case HResize: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_EW; break;
    case VResize: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_NS; break;
    case ResizeAll: sokol_cursor = SAPP_MOUSECURSOR_RESIZE_ALL; break;
    default: assert(false); break;
    }
    sapp_set_mouse_cursor(sokol_cursor);
}

//----------------------------------------------------------------------------------------------------------------------------
void MouseCursors::Default()
{
    sapp_set_mouse_cursor(SAPP_MOUSECURSOR_DEFAULT);
}
