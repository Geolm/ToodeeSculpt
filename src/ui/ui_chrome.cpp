#include "../../third_party/clay.h"

#include "ui.h"
#include "ui_internal.h"
#include "ui_chrome.h"
#include "../editor/Editor.h"
#include "../icons.h"
#include "../renderer/renderer.h"
#include "../system/vec2.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Clay's sizing macros initialize only the min of minMax, by design.
#pragma clang diagnostic ignored "-Wmissing-field-initializers"

//-----------------------------------------------------------------------------------------------------------------------------
static Clay_Color ui_color(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return (Clay_Color) { .r = (float)r, .g = (float)g, .b = (float)b, .a = (float)a };
}

static Clay_Color ui_text_color() { return ui_color(236, 238, 242, 255); }
static Clay_Color ui_dim_color() { return ui_color(154, 161, 173, 255); }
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
[[maybe_unused]] static bool ui_button(struct ui_context* ui, Clay_ElementId id, const char* label, bool enabled)
{
    bool hovered = Clay_PointerOver(id);
    bool pressed = hovered && ui->pointer_down;
    CLAY({ .id = id,
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(40) },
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
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(168), CLAY_SIZING_FIT(0) },
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } }
 }) {
            ui_text(label, 0, 22, ui_text_color());
        }
        committed = ui_slider(ui, id, value, min, max, step);
        char buffer[32];
        snprintf(buffer, sizeof(buffer), format, *value);
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(64), CLAY_SIZING_FIT(0) },
                       .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } }
 }) {
            ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 22, ui_dim_color());
        }
    }
    return committed;
}

//-----------------------------------------------------------------------------------------------------------------------------
[[maybe_unused]] static uint32_t ui_segmented(struct ui_context* ui, const char* label, const char* const* labels, uint32_t count, uint32_t selected)
{
    Clay_String id_string = { .isStaticallyAllocated = false, .length = (int32_t)strlen(label), .chars = label };
    uint32_t result = selected;
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .childGap = 4,
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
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
static void ui_declare_menubar(void)
{
    CLAY({ .id = CLAY_ID("MenuBar"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(64) },
                       .padding = { 14, 14, 0, 0 },
                       .childGap = 24,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(30, 32, 36, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        ui_text("File", 0, 23, ui_text_color());
        ui_text("Edit", 0, 23, ui_text_color());
        ui_text("Options", 0, 23, ui_text_color());
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_action_strip(void)
{
    CLAY({ .id = CLAY_ID("ActionStrip"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) },
                       .padding = { 14, 14, 0, 0 },
                       .childGap = 28,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT },
           .backgroundColor = ui_color(38, 40, 45, 255),
           .border = { .color = ui_color(23, 24, 28, 255), .width = { .bottom = 1 } } }) {
        ui_text("Options", 1, 23, ui_dim_color());
        ui_text("Snap to grid", 0, 22, ui_text_color());
        ui_text("Show grid", 0, 22, ui_text_color());
        ui_text("Grid subdivision", 0, 22, ui_text_color());
        ui_text("Culling debug", 0, 22, ui_text_color());
        ui_text("AABB debug", 0, 22, ui_text_color());
        ui_text("Debug section", 0, 22, ui_text_color());
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_new_shape(struct ui_context* ui, Editor* editor)
{
    static const struct { enum icon_type icon; primitive_shape shape; } new_shapes[8] = {
        { ICON_DISC, shape_disc }, { ICON_ORIENTEDBOX, shape_oriented_box },
        { ICON_ELLIPSE, shape_oriented_ellipse }, { ICON_PIE, shape_pie },
        { ICON_ARC, shape_arc }, { ICON_TRIANGLE, shape_triangle },
        { ICON_SPLINE, shape_spline }, { ICON_TRAPEZOID, shape_trapezoid }
    };

    for (uint32_t row = 0; row < 2; ++row)
    {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) },
                       .childGap = 6,
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
            for (uint32_t col = 0; col < 4; ++col)
            {
                uint32_t index = row * 4 + col;
                if (ui_icon_button(ui, CLAY_IDI("NewShape", index), new_shapes[index].icon, editor->IsIdle()))
                    editor->StartNewShape(new_shapes[index].shape);
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_scene(struct ui_context* ui, Editor* editor)
{
    float smooth_blend = editor->GetSmoothBlend();
    bool committed = ui_slider_row(ui, CLAY_ID("SceneSmoothBlend"), "Smooth blend", &smooth_blend, 0.f, 100.f, 0.01f, "%3.2f");
    if (smooth_blend != editor->GetSmoothBlend())
        editor->SetSmoothBlend(smooth_blend);
    if (committed)
        editor->CommitScene();

    float alpha = editor->GetAlphaValue();
    committed = ui_slider_row(ui, CLAY_ID("SceneAlpha"), "Alpha", &alpha, 0.f, 1.f, 0.01f, "%1.2f");
    if (alpha != editor->GetAlphaValue())
        editor->SetAlphaValue(alpha);
    if (committed)
        editor->CommitScene();

    bool global_outline = editor->GetGlobalOutline();
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(24) },
                       .childGap = 8,
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
        CLAY({ .layout = { .sizing = { CLAY_SIZING_FIXED(168), CLAY_SIZING_FIT(0) },
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } }
 }) {
            ui_text("Global outline", 0, 22, ui_text_color());
        }
        ui_toggle(ui, CLAY_ID("SceneGlobalOutline"), &global_outline);
        CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) } }
 }) {}
    }
    if (global_outline != editor->GetGlobalOutline())
        editor->SetGlobalOutline(global_outline);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_left_panel(struct ui_context* ui, Editor* editor)
{
    static const char* shape_names[8] = { "Trapezoid", "Ellipse", "Spline", "Arc", "Pie", "Box", "Triangle", "Disc" };

    CLAY({ .id = CLAY_ID("LeftPanel"),
           .layout = { .sizing = { CLAY_SIZING_FIXED(380), CLAY_SIZING_GROW(0) },
                       .padding = CLAY_PADDING_ALL(20),
                       .childGap = 12,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM },
           .backgroundColor = ui_color(48, 51, 57, 255),
           .border = { .color = ui_color(23, 24, 28, 255),
                       .width = { .right = 1 } } }) {
        ui_text("Shapes", 1, 28, ui_text_color());
        ui_section_text("NEW SHAPE");
        ui_declare_new_shape(ui, editor);
        ui_section_text("LAYERS");
        CLAY({ .id = CLAY_ID("LayersScroll"),
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) } },
               .clip = { .horizontal = false, .vertical = true, .childOffset = Clay_GetScrollOffset() } }) {
            CLAY({ .id = CLAY_ID("LayersList"),
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0) },
                       .childGap = 8,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM }
 }) {
                for (uint32_t i = 0; i < 24; ++i)
                {
                    char buffer[32];
                    snprintf(buffer, sizeof(buffer), "%s  #%d", shape_names[i % 8], (int)i + 1);
                    CLAY({ .id = CLAY_IDI("LayerRow", i),
                           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(44) },
                       .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } }
 }) {
                        ui_text_slice(buffer, (int32_t)strlen(buffer), 0, 23, ui_text_color());
                    }
                }
            }
        }
        ui_section_text("SCENE");
        ui_declare_scene(ui, editor);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_transform(struct ui_context* ui, Editor* editor)
{
    bool enabled = editor->HasSelection() && editor->IsIdle();
    CLAY({ .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(56) },
                       .childGap = 6,
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
        if (ui_icon_button(ui, CLAY_ID("TransformScale"), ICON_SCALE, enabled))
            editor->StartScale();
        if (ui_icon_button(ui, CLAY_ID("TransformRotate"), ICON_ROTATE, enabled))
            editor->StartRotate();
        if (ui_icon_button(ui, CLAY_ID("TransformLayerUp"), ICON_LAYERUP, enabled))
            editor->MoveLayerUp();
        if (ui_icon_button(ui, CLAY_ID("TransformLayerDown"), ICON_LAYERDOWN, enabled))
            editor->MoveLayerDown();
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_right_panel(struct ui_context* ui, Editor* editor)
{
    CLAY({ .id = CLAY_ID("RightPanel"),
           .layout = { .sizing = { CLAY_SIZING_FIXED(360), CLAY_SIZING_GROW(0) },
                       .padding = CLAY_PADDING_ALL(20),
                       .childGap = 12,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM },
           .backgroundColor = ui_color(48, 51, 57, 255),
           .border = { .color = ui_color(23, 24, 28, 255),
                       .width = { .left = 1 } } }) {
        ui_text("Inspector", 1, 28, ui_text_color());
        ui_section_text("SELECTED SHAPE");
        ui_placeholder_text("Width  84.00");
        ui_section_text("APPEARANCE");
        ui_placeholder_text("Thickness  12.00");
        ui_placeholder_text("Color  #F280B8");
        ui_section_text("TRANSFORM");
        ui_declare_transform(ui, editor);
        ui_section_text("DEBUG");
        ui_placeholder_text("Frame  1,284");
        ui_placeholder_text("Draw cmds  42");
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_declare_chrome(struct ui_context* ui, Editor* editor)
{
    CLAY({ .id = CLAY_ID("Root"),
           .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                       .layoutDirection = CLAY_TOP_TO_BOTTOM }
 }) {
        ui_declare_menubar();
        ui_declare_action_strip();
        CLAY({ .id = CLAY_ID("Body"),
               .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
                       .layoutDirection = CLAY_LEFT_TO_RIGHT }
 }) {
            ui_declare_left_panel(ui, editor);
            CLAY({ .id = CLAY_ID("Canvas"),
                   .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) } }
 }) {}
            ui_declare_right_panel(ui, editor);
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_draw_chrome(struct ui_context* ui, float delta_time, float scroll_x, float scroll_y, Editor* editor)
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
