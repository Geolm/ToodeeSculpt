#pragma once

struct ui_context;

#ifdef __cplusplus
extern "C" {
#endif

// Fixed chrome geometry, also used by App to derive the edition zone.
#define UI_MENUBAR_HEIGHT (64.f)
#define UI_ACTION_STRIP_HEIGHT (56.f)
#define UI_LEFT_PANEL_WIDTH (380.f)
#define UI_RIGHT_PANEL_WIDTH (360.f)

// Declares the fixed chrome (menubar, action strip, left and right panels), computes the layout
// against the renderer canvas size and draws the resulting render commands. Widgets read and
// mutate editor state through editor. Scroll deltas are wheel notches in the sokol convention,
// positive when scrolling up.
void ui_draw_chrome(struct ui_context* ui, float delta_time, float scroll_x, float scroll_y, void* editor);

#ifdef __cplusplus
}
#endif
