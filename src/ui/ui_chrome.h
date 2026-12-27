#pragma once

class Editor;
struct ui_context;

// Declares the fixed chrome (menubar, action strip, left and right panels), computes the layout
// against the renderer canvas size and draws the resulting render commands. Widgets read and
// mutate editor state through editor. Scroll deltas are wheel notches in the sokol convention,
// positive when scrolling up.
void ui_draw_chrome(struct ui_context* ui, float delta_time, float scroll_x, float scroll_y, Editor* editor);
