#include "../../third_party/clay.h"

#include "ui.h"
#include "ui_internal.h"
#include "ui_chrome.h"
#include "../editor/editor_api.h"
#include "../editor/primitive.h"
#include "../editor/primitive_list.h"
#include "../icons.h"
#include "../renderer/renderer.h"
#include "../system/color.h"
#include "../system/vec2.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Clay's sizing macros initialize only the min of minMax, by design.
#pragma clang diagnostic ignored "-Wmissing-field-initializers"

//-----------------------------------------------------------------------------------------------------------------------------
static Clay_Color ui_color(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    Clay_Color color = { .r = (float)r, .g = (float)g, .b = (float)b, .a = (float)a };
    return color;
}

static Clay_Color ui_text_color(void) { return ui_color(236, 238, 242, 255); }
static Clay_Color ui_dim_color(void) { return ui_color(154, 161, 173, 255); }
static Clay_Color ui_button_color(bool enabled, bool hovered, bool pressed)
{
    if (!enabled)
        return ui_color(48, 51, 57, 255);
    if (pressed)
        return ui_color(52, 55, 62, 255);
    if (hovered)
        return ui_color(78, 82, 90, 255);
    return ui_color(62, 65, 72, 255);
}

static Clay_Color ui_packed_color(uint32_t packed)
{
    return ui_color(packed_color_get_red(packed), packed_color_get_green(packed), packed_color_get_blue(packed), 255);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_text(const char* text, uint16_t font_id, uint16_t font_size, Clay_Color color)
{
    Clay_String slice = { .isStaticallyAllocated = false, .length = (int32_t)strlen(text), .chars = text };
    CLAY_TEXT(slice, CLAY_TEXT_CONFIG({ .textColor = color, .fontId = font_id, .fontSize = font_size }));
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_text_slice(const char* text, int32_t length, uint16_t font_id, uint16_t font_size, Clay_Color color)
{
    Clay_String slice = { .isStaticallyAllocated = false, .length = length, .chars = text };
    CLAY_TEXT(slice, CLAY_TEXT_CONFIG({ .textColor = color, .fontId = font_id, .fontSize = font_size }));
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_section_text(const char* text)
{
    ui_text(text, 0, 19, ui_dim_color());
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_placeholder_text(const char* text)
{
    ui_text(text, 0, 23, ui_text_color());
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_button(struct ui_context* ui, Clay_ElementId id, const char* label, bool enabled)
{
    bool hovered = Clay_PointerOver(id);
    bool pressed = hovered && ui->pointer_down;
    CLAY({ .id = id,
           .layout = { .sizing = { CLAY_SIZING_FIXED(140), CLAY_SIZING_FIXED(40) },
                       .padding = CLAY_PADDING_ALL(8),
                       .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } },
           .backgroundColor = ui_button_color(enabled, hovered, pressed),
           .cornerRadius = CLAY_CORNER_RADIUS(6) }) {
        ui_text(label, 0, 22, enabled ? ui_text_color() : ui_dim_color());
    }
    return enabled && hovered && ui->pointer_pressed_this_frame;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_icon_button(struct ui_context* ui, Clay_ElementId id, enum icon_type icon, bool enabled)
{
    bool hovered = Clay_PointerOver(id);
    bool pressed = hovered && ui->pointer_down;
    CLAY({ .id = id,
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) } },
           .backgroundColor = ui_button_color(enabled, hovered, pressed),
           .cornerRadius = CLAY_CORNER_RADIUS(6),
           .custom = { .customData = (void*)(intptr_t)icon } }) {}
    return enabled && hovered && ui->pointer_pressed_this_frame;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_toggle(struct ui_context* ui, Clay_ElementId id, bool* value)
{
    bool on = *value;
    bool hovered = Clay_PointerOver(id);
    CLAY({ .id = id,
           .layout = { .sizing = { CLAY_SIZING_FIXED(54), CLAY_SIZING_FIXED(30) },
                       .padding = { (uint16_t)(on ? 30 : 4), 0, 0, 0 },
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = on ? ui_color(66, 120, 190, 255) : ui_color(38, 40, 45, 255),
           .cornerRadius = CLAY_CORNER_RADIUS(15) }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(20), CLAY_SIZING_FIXED(20) } },
               .backgroundColor = ui_text_color(),
               .cornerRadius = CLAY_CORNER_RADIUS(10) }) {}
    }
    if (hovered && ui->pointer_pressed_this_frame)
        *value = !*value;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_labeled_toggle(struct ui_context* ui, Clay_ElementId id, const char* label, bool* value)
{
    CLAY({ .layout = { .sizing = { CLAY_SIZING_FIT(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 8,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        ui_text(label, 0, 22, ui_text_color());
        ui_toggle(ui, id, value);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_slider(struct ui_context* ui, Clay_ElementId id, float* value, float min, float max, float step)
{
    bool hovered = Clay_PointerOver(id);
    bool dragging = ui->slider_dragging && ui->slider_drag_id == id.id;
    Clay_ElementData data = Clay_GetElementData(id);

    if (hovered && ui->pointer_pressed_this_frame)
    {
        dragging = true;
        ui->slider_dragging = true;
        ui->slider_drag_id = id.id;
    }

    if (dragging && ui->pointer_down && data.found && data.boundingBox.width > 0.f)
    {
        float t = float_clamp((ui->pointer_x - data.boundingBox.x) / data.boundingBox.width, 0.f, 1.f);
        float v = min + t * (max - min);
        if (step > 0.f)
            v = roundf(v / step) * step;
        *value = float_clamp(v, min, max);
    }

    bool committed = false;
    if (dragging && ui->pointer_released_this_frame)
    {
        dragging = false;
        ui->slider_dragging = false;
        committed = true;
    }

    float t = (max > min) ? float_clamp((*value - min) / (max - min), 0.f, 1.f) : 0.f;
    float width = data.found ? data.boundingBox.width : 200.f;
    uint16_t thumb_x = (uint16_t)float_clamp(t * width - 7.f, 0.f, float_max(width - 14.f, 0.f));

    CLAY({ .id = id,
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .padding = { thumb_x, 0, 0, 0 },
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(38, 40, 45, 255),
           .cornerRadius = CLAY_CORNER_RADIUS(6) }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(14), CLAY_SIZING_FIXED(24) } },
               .backgroundColor = ui_color(66, 120, 190, 255),
               .cornerRadius = CLAY_CORNER_RADIUS(4) }) {}
    }
    return committed;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_slider_row(struct ui_context* ui, Clay_ElementId id, const char* label, float* value,
                          float min, float max, float step, const char* format)
{
    bool committed = false;
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 8,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(168), CLAY_SIZING_FIT(0) },
                           .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } } }) {
            ui_text(label, 0, 22, ui_text_color());
        }
        committed = ui_slider(ui, id, value, min, max, step);
        char buffer[32];
        snprintf(buffer, sizeof(buffer), format, *value);
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(64), CLAY_SIZING_FIT(0) },
                           .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } } }) {
            ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_dim_color());
        }
    }
    return committed;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_slider_compact(struct ui_context* ui, Clay_ElementId id, const char* label, float* value,
                              float min, float max, float step, const char* format)
{
    bool committed = false;
    CLAY({ .layout = { .sizing = { CLAY_SIZING_FIT(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 8,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        ui_text(label, 0, 22, ui_text_color());
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(160), CLAY_SIZING_FIXED(44) } } }) {
            committed = ui_slider(ui, id, value, min, max, step);
        }
        char buffer[32];
        snprintf(buffer, sizeof(buffer), format, *value);
        ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_dim_color());
    }
    return committed;
}

//-----------------------------------------------------------------------------------------------------------------------------
static uint32_t ui_segmented(struct ui_context* ui, const char* label, const char* const* labels, uint32_t count, uint32_t selected)
{
    Clay_String id_string = { .isStaticallyAllocated = false, .length = (int32_t)strlen(label), .chars = label };
    uint32_t result = selected;
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 4,
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        for (uint32_t i = 0; i < count; ++i)
        {
            Clay_ElementId id = Clay_GetElementIdWithIndex(id_string, i);
            bool hovered = Clay_PointerOver(id);
            CLAY({ .id = id,
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                               .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } },
                   .backgroundColor = (i == selected) ? ui_color(66, 120, 190, 255)
                               : (hovered ? ui_color(78, 82, 90, 255) : ui_color(62, 65, 72, 255)),
                   .cornerRadius = CLAY_CORNER_RADIUS(6) }) {
                ui_text(labels[i], 0, 21, ui_text_color());
            }
            if (hovered && ui->pointer_pressed_this_frame)
                result = i;
        }
    }
    return result;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_menubar(struct ui_context* ui, void* editor)
{
    CLAY({ .id = CLAY_ID("MenuBar"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(UI_MENUBAR_HEIGHT) },
                       .padding = { 14, 14, 0, 0 },
                       .childGap = 24,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(30, 32, 36, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        if (ui_button(ui, CLAY_ID("MenuFile"), "File", true))
            ui->menu_open = (ui->menu_open == 1) ? 0 : 1;
        if (ui_button(ui, CLAY_ID("MenuEdit"), "Edit", true))
            ui->menu_open = (ui->menu_open == 2) ? 0 : 2;
        if (ui_button(ui, CLAY_ID("MenuOptions"), "Options", true))
            ui->menu_open = 0;
        (void)editor;
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_action_strip(struct ui_context* ui, void* editor)
{
    bool snap = editor_get_snap_to_grid(editor);
    bool show_grid = editor_get_show_grid(editor);
    bool culling = editor_get_culling_debug(editor);
    bool aabb = editor_get_aabb_debug(editor);
    bool debug_section = editor_is_debug_section_open(editor);
    float subdivision = editor_get_grid_subdivision(editor);

    CLAY({ .id = CLAY_ID("ActionStrip"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(UI_ACTION_STRIP_HEIGHT) },
                       .padding = { 14, 14, 0, 0 },
                       .childGap = 28,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(38, 40, 45, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        ui_labeled_toggle(ui, CLAY_ID("OptSnap"), "Snap to grid", &snap);
        ui_labeled_toggle(ui, CLAY_ID("OptShowGrid"), "Show grid", &show_grid);
        if (ui_slider_compact(ui, CLAY_ID("OptGridSubdivision"), "Grid subdivision", &subdivision, 4.f, 50.f, 1.f, "%2.0f"))
            editor_set_grid_subdivision(editor, subdivision);
        ui_labeled_toggle(ui, CLAY_ID("OptCulling"), "Culling debug", &culling);
        ui_labeled_toggle(ui, CLAY_ID("OptAABB"), "AABB debug", &aabb);
        ui_labeled_toggle(ui, CLAY_ID("OptDebugSection"), "Debug section", &debug_section);
    }
    if (snap != editor_get_snap_to_grid(editor))
        editor_set_snap_to_grid(editor, snap);
    if (show_grid != editor_get_show_grid(editor))
        editor_set_show_grid(editor, show_grid);
    if (culling != editor_get_culling_debug(editor))
        editor_set_culling_debug(editor, culling);
    if (aabb != editor_get_aabb_debug(editor))
        editor_set_aabb_debug(editor, aabb);
    if (debug_section != editor_is_debug_section_open(editor))
        editor_set_debug_section_open(editor, debug_section);
    if (subdivision != editor_get_grid_subdivision(editor))
        editor_set_grid_subdivision(editor, subdivision);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_menu_section(struct ui_context* ui, void* editor)
{
    if (ui->menu_open == 0)
        return;
    CLAY({ .id = CLAY_ID("MenuSection"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(UI_ACTION_STRIP_HEIGHT) },
                       .padding = { 14, 14, 0, 0 },
                       .childGap = 12,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(44, 47, 53, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        if (ui->menu_open == 1)
        {
            if (ui_button(ui, CLAY_ID("MenuNew"), "New", true)) { editor_new(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuLoad"), "Load", true)) { editor_load(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuSave"), "Save", true)) { editor_save(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuExport"), "Export", true)) { editor_export(editor); ui->menu_open = 0; }
        }
        else
        {
            if (ui_button(ui, CLAY_ID("MenuUndo"), "Undo", true)) { editor_undo(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuDelete"), "Delete", true)) { editor_delete(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuCopy"), "Copy", true)) { editor_copy(editor); ui->menu_open = 0; }
            if (ui_button(ui, CLAY_ID("MenuPaste"), "Paste", true)) { editor_paste(editor); ui->menu_open = 0; }
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_banner(struct ui_context* ui, void* editor)
{
    if (!editor_is_popup_open(editor))
        return;
    CLAY({ .id = CLAY_ID("PopupBanner"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(64) },
                       .padding = { 20, 20, 0, 0 },
                       .childGap = 16,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(52, 70, 110, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        ui_text(editor_get_popup_title(editor), 1, 23, ui_text_color());
        ui_text(editor_get_popup_message(editor), 0, 22, ui_text_color());
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) } } }) {}
        if (ui_button(ui, CLAY_ID("PopupOk"), "OK", true))
            editor_dismiss_popup(editor);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_new_shape(struct ui_context* ui, void* editor)
{
    static const struct { enum icon_type icon; enum primitive_shape shape; } new_shapes[8] = {
        { ICON_DISC, shape_disc }, { ICON_ORIENTEDBOX, shape_oriented_box },
        { ICON_ELLIPSE, shape_oriented_ellipse }, { ICON_PIE, shape_pie },
        { ICON_ARC, shape_arc }, { ICON_TRIANGLE, shape_triangle },
        { ICON_SPLINE, shape_spline }, { ICON_TRAPEZOID, shape_trapezoid }
    };

    for (uint32_t row = 0; row < 2; ++row)
    {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) },
                           .childGap = 6,
                           .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
            for (uint32_t col = 0; col < 4; ++col)
            {
                uint32_t index = row * 4 + col;
                if (ui_icon_button(ui, CLAY_IDI("NewShape", index), new_shapes[index].icon, editor_is_idle(editor)))
                    editor_start_new_shape(editor, new_shapes[index].shape);
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_scene(struct ui_context* ui, void* editor)
{
    float smooth_blend = editor_get_smooth_blend(editor);
    bool committed = ui_slider_row(ui, CLAY_ID("SceneSmoothBlend"), "Smooth blend", &smooth_blend, 0.f, 100.f, 0.01f, "%3.2f");
    if (smooth_blend != editor_get_smooth_blend(editor))
        editor_set_smooth_blend(editor, smooth_blend);
    if (committed)
        editor_commit_scene(editor);

    float alpha = editor_get_alpha(editor);
    committed = ui_slider_row(ui, CLAY_ID("SceneAlpha"), "Alpha", &alpha, 0.f, 1.f, 0.01f, "%1.2f");
    if (alpha != editor_get_alpha(editor))
        editor_set_alpha(editor, alpha);
    if (committed)
        editor_commit_scene(editor);

    bool global_outline = editor_get_global_outline(editor);
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 8,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(168), CLAY_SIZING_FIT(0) },
                           .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } } }) {
            ui_text("Global outline", 0, 22, ui_text_color());
        }
        ui_toggle(ui, CLAY_ID("SceneGlobalOutline"), &global_outline);
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) } } }) {}
    }
    if (global_outline != editor_get_global_outline(editor))
        editor_set_global_outline(editor, global_outline);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_shapes(struct ui_context* ui, void* editor)
{
    uint32_t count = editor_get_primitive_count(editor);
    uint32_t selected = editor_get_selected_index(editor);
    if (count == 0)
    {
        ui_placeholder_text("No shapes yet");
        return;
    }
    for (uint32_t index = count; index-- > 0;)
    {
        Clay_ElementId id = CLAY_IDI("ShapeRow", index);
        bool is_selected = (index == selected);
        bool hovered = Clay_PointerOver(id);
        char buffer[48];
        snprintf(buffer, sizeof(buffer), "%s  #%u", primitive_shape_name(plist_get(index)->m_Shape), index + 1);
        CLAY({ .id = id,
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                           .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } },
               .backgroundColor = is_selected ? ui_color(66, 120, 190, 255)
                               : (hovered ? ui_color(62, 65, 72, 255) : ui_color(0, 0, 0, 0)),
               .cornerRadius = CLAY_CORNER_RADIUS(6) }) {
            ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 23, ui_text_color());
        }
        if (hovered && ui->pointer_pressed_this_frame)
            editor_select_index(editor, index);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_left_panel(struct ui_context* ui, void* editor)
{
    CLAY({ .id = CLAY_ID("LeftPanel"),
           .layout = { .sizing = { CLAY_SIZING_FIXED(UI_LEFT_PANEL_WIDTH), CLAY_SIZING_GROW(0) },
                       .padding = CLAY_PADDING_ALL(20),
                       .childGap = 12,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM },
           .backgroundColor = ui_color(48, 51, 57, 255),
           .border = { .color = ui_color(23, 24, 28, 255),
                       .width = { .right = 1 } } }) {
        ui_text("Shapes", 1, 28, ui_text_color());
        ui_section_text("NEW SHAPE");
        ui_declare_new_shape(ui, editor);
        ui_section_text("SHAPES");
        CLAY({ .id = CLAY_ID("ShapesScroll"),
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) } },
               .clip = { .horizontal = false, .vertical = true, .childOffset = Clay_GetScrollOffset() } }) {
            CLAY({ .id = CLAY_ID("ShapesList"),
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) },
                               .childGap = 8,
                               .layoutDirection = CLAY_TOP_TO_BOTTOM } }) {
                ui_declare_shapes(ui, editor);
            }
        }
        ui_section_text("SCENE");
        ui_declare_scene(ui, editor);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_transform(struct ui_context* ui, void* editor)
{
    bool enabled = editor_has_selection(editor) && editor_is_idle(editor);
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) },
                       .childGap = 6,
                       .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
        if (ui_icon_button(ui, CLAY_ID("TransformScale"), ICON_SCALE, enabled))
            editor_start_scale(editor);
        if (ui_icon_button(ui, CLAY_ID("TransformRotate"), ICON_ROTATE, enabled))
            editor_start_rotate(editor);
        if (ui_icon_button(ui, CLAY_ID("TransformLayerUp"), ICON_LAYERUP, enabled))
            editor_move_layer_up(editor);
        if (ui_icon_button(ui, CLAY_ID("TransformLayerDown"), ICON_LAYERDOWN, enabled))
            editor_move_layer_down(editor);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool ui_inspector_slider(struct ui_context* ui, void* editor, struct primitive* selected, Clay_ElementId id,
                                const char* label, float* value, float min, float max, float step, const char* format)
{
    float before = *value;
    bool committed = ui_slider_row(ui, id, label, value, min, max, step, format);
    if (*value != before)
        primitive_update_aabb(selected);
    if (committed)
        editor_commit_selected(editor);
    return committed;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_inspector(struct ui_context* ui, void* editor)
{
    struct primitive* selected = editor_get_selected_primitive(editor);
    if (selected == NULL)
    {
        ui_placeholder_text("No shape selected");
        return;
    }

    ui_text(primitive_shape_name(selected->m_Shape), 1, 23, ui_text_color());
    switch (selected->m_Shape)
    {
    case shape_disc:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspRadius"), "Radius", &selected->m_Roundness, 0.f, 1000.f, 1.f, "%3.0f");
        break;
    case shape_oriented_ellipse:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspWidth"), "Width", &selected->m_Width, 0.f, 1000.f, 0.1f, "%3.2f");
        break;
    case shape_triangle:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspRoundness"), "Roundness", &selected->m_Roundness, 0.f, 100.f, 0.1f, "%3.2f");
        break;
    case shape_oriented_box:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspWidth"), "Width", &selected->m_Width, 0.f, 1000.f, 0.1f, "%3.2f");
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspRoundness"), "Roundness", &selected->m_Roundness, 0.f, 100.f, 0.1f, "%3.2f");
        break;
    case shape_pie:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspAperture"), "Aperture", &selected->m_Aperture, 0.f, VEC2_PI, 0.01f, "%3.2f");
        break;
    case shape_spline:
    {
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "Num arcs  %u", selected->m_NumArcs);
        ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_text_color());
        break;
    }
    case shape_trapezoid:
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspWidth1"), "Width 1", &selected->m_Width, 0.f, 400.f, 1.f, "%3.0f");
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspWidth2"), "Width 2", &selected->m_Radius, 0.f, 400.f, 1.f, "%3.0f");
        ui_inspector_slider(ui, editor, selected, CLAY_ID("InspRoundness"), "Roundness", &selected->m_Roundness, 0.f, 100.f, 0.1f, "%3.2f");
        break;
    default:
        break;
    }

    ui_section_text("APPEARANCE");
    static const char* const fillmode_names[fill_last] = { "solid", "outline", "hollow" };
    uint32_t fillmode = ui_segmented(ui, "Fillmode", fillmode_names, fill_last, (uint32_t)selected->m_Fillmode);
    if (fillmode != (uint32_t)selected->m_Fillmode)
    {
        selected->m_Fillmode = (enum primitive_fillmode)fillmode;
        primitive_update_aabb(selected);
        editor_commit_selected(editor);
    }
    ui_inspector_slider(ui, editor, selected, CLAY_ID("InspThickness"), "Thickness", &selected->m_Thickness, 0.f, primitive_max_thickness, 0.1f, "%3.2f");

    ui_section_text("COLOR");
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) } },
           .backgroundColor = ui_packed_color(color4f_to_packed_color(selected->m_Color)),
           .cornerRadius = CLAY_CORNER_RADIUS(6) }) {}
    ui_inspector_slider(ui, editor, selected, CLAY_ID("InspRed"), "Red", &selected->m_Color.red, 0.f, 1.f, 0.001f, "%1.2f");
    ui_inspector_slider(ui, editor, selected, CLAY_ID("InspGreen"), "Green", &selected->m_Color.green, 0.f, 1.f, 0.001f, "%1.2f");
    ui_inspector_slider(ui, editor, selected, CLAY_ID("InspBlue"), "Blue", &selected->m_Color.blue, 0.f, 1.f, 0.001f, "%1.2f");

    ui_section_text("PALETTE");
    uint32_t entries_per_row = 8;
    for (uint32_t row_start = 0; row_start < primitive_palette.num_entries; row_start += entries_per_row)
    {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(36) },
                           .childGap = 4,
                           .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
            for (uint32_t i = row_start; i < row_start + entries_per_row && i < primitive_palette.num_entries; ++i)
            {
                Clay_ElementId id = CLAY_IDI("PaletteSwatch", i);
                bool hovered = Clay_PointerOver(id);
                color4f swatch_color = unpacked_color(primitive_palette.entries[i]);
                bool is_current = color4f_similar(&selected->m_Color, &swatch_color, 1.f / 255.f);
                CLAY({ .id = id,
                       .layout = { .sizing = { CLAY_SIZING_FIXED(36), CLAY_SIZING_FIXED(36) } },
                       .backgroundColor = ui_packed_color(primitive_palette.entries[i]),
                       .cornerRadius = CLAY_CORNER_RADIUS(4),
                       .border = is_current ? (Clay_BorderElementConfig) { .color = ui_text_color(), .width = { .left = 2, .right = 2, .top = 2, .bottom = 2 } }
                                            : (Clay_BorderElementConfig) { .color = ui_color(0, 0, 0, 0), .width = { 0, 0, 0, 0 } } }) {}
                if (hovered && ui->pointer_pressed_this_frame)
                {
                    selected->m_Color = unpacked_color(primitive_palette.entries[i]);
                    editor_commit_selected(editor);
                }
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_debug(struct ui_context* ui, void* editor)
{
    (void)ui;
    ui_section_text("DEBUG");
    char buffer[48];
    snprintf(buffer, sizeof(buffer), "Undo buffer  %3.2f%%", editor_get_undo_buffer_usage(editor));
    ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_text_color());
    snprintf(buffer, sizeof(buffer), "Undo states  %3.2f%%", editor_get_undo_states_usage(editor));
    ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_text_color());
    snprintf(buffer, sizeof(buffer), "Undo stack  %u", editor_get_undo_num_states(editor));
    ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_text_color());
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_right_panel(struct ui_context* ui, void* editor)
{
    CLAY({ .id = CLAY_ID("RightPanel"),
           .layout = { .sizing = { CLAY_SIZING_FIXED(UI_RIGHT_PANEL_WIDTH), CLAY_SIZING_GROW(0) },
                       .padding = CLAY_PADDING_ALL(20),
                       .childGap = 12,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM },
           .backgroundColor = ui_color(48, 51, 57, 255),
           .border = { .color = ui_color(23, 24, 28, 255),
                       .width = { .left = 1 } } }) {
        ui_text("Inspector", 1, 28, ui_text_color());
        CLAY({ .id = CLAY_ID("InspectorScroll"),
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) } },
               .clip = { .horizontal = false, .vertical = true, .childOffset = Clay_GetScrollOffset() } }) {
            CLAY({ .id = CLAY_ID("InspectorList"),
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) },
                               .childGap = 12,
                               .layoutDirection = CLAY_TOP_TO_BOTTOM } }) {
                ui_section_text("SELECTED SHAPE");
                ui_declare_inspector(ui, editor);
            }
        }
        ui_section_text("TRANSFORM");
        ui_declare_transform(ui, editor);
        if (editor_is_debug_section_open(editor))
            ui_declare_debug(ui, editor);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_chrome(struct ui_context* ui, void* editor)
{
    CLAY({ .id = CLAY_ID("Root"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                       .layoutDirection = CLAY_TOP_TO_BOTTOM } }) {
        ui_declare_menubar(ui, editor);
        ui_declare_action_strip(ui, editor);
        ui_declare_menu_section(ui, editor);
        CLAY({ .id = CLAY_ID("Body"),
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                           .layoutDirection = CLAY_LEFT_TO_RIGHT } }) {
            ui_declare_left_panel(ui, editor);
            CLAY({ .id = CLAY_ID("CanvasColumn"),
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                               .layoutDirection = CLAY_TOP_TO_BOTTOM } }) {
                ui_declare_banner(ui, editor);
                CLAY({ .id = CLAY_ID("Canvas"),
                       .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) } } }) {}
            }
            ui_declare_right_panel(ui, editor);
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_draw_chrome(struct ui_context* ui, float delta_time, float scroll_x, float scroll_y, void* editor)
{
    vec2 canvas_size = renderer_canvas_size(ui->renderer);
    Clay_SetLayoutDimensions((Clay_Dimensions) { .width = canvas_size.x, .height = canvas_size.y });
    Clay_SetPointerState((Clay_Vector2) { .x = ui->pointer_x, .y = ui->pointer_y }, ui->pointer_down);
    Clay_UpdateScrollContainers(true, (Clay_Vector2) { .x = scroll_x, .y = scroll_y }, delta_time);

    Clay_BeginLayout();
    ui_declare_chrome(ui, editor);
    Clay_RenderCommandArray commands = Clay_EndLayout();
    ui_render_commands(ui->renderer, commands);
}
