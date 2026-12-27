#include "../../third_party/clay.h"

#include "ui.h"
#include "ui_internal.h"
#include "../icons.h"
#include <stdint.h>

static enum od_font ui_font(uint16_t font_id)
{
    return (font_id == 1) ? od_font_bold : od_font_regular;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_draw_border(struct renderer* renderer, Clay_BoundingBox box, Clay_BorderRenderData border)
{
    draw_color color = ui_clay_color_to_draw_color(border.color.r, border.color.g, border.color.b, border.color.a);
    if (border.width.left > 0)
        renderer_draw_line(renderer, (vec2) { box.x + (float)border.width.left * 0.5f, box.y },
                           (vec2) { box.x + (float)border.width.left * 0.5f, box.y + box.height }, (float)border.width.left, color);
    if (border.width.right > 0)
        renderer_draw_line(renderer, (vec2) { box.x + box.width - (float)border.width.right * 0.5f, box.y },
                           (vec2) { box.x + box.width - (float)border.width.right * 0.5f, box.y + box.height }, (float)border.width.right, color);
    if (border.width.top > 0)
        renderer_draw_line(renderer, (vec2) { box.x, box.y + (float)border.width.top * 0.5f },
                           (vec2) { box.x + box.width, box.y + (float)border.width.top * 0.5f }, (float)border.width.top, color);
    if (border.width.bottom > 0)
        renderer_draw_line(renderer, (vec2) { box.x, box.y + box.height - (float)border.width.bottom * 0.5f },
                           (vec2) { box.x + box.width, box.y + box.height - (float)border.width.bottom * 0.5f }, (float)border.width.bottom, color);
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_render_commands(struct renderer* renderer, Clay_RenderCommandArray commands)
{
    for (int32_t i = 0; i < commands.length; ++i)
    {
        Clay_RenderCommand* cmd = &commands.internalArray[i];
        Clay_BoundingBox box = cmd->boundingBox;
        switch (cmd->commandType)
        {
        case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
            renderer_draw_rounded_box(renderer, box.x, box.y, box.x + box.width, box.y + box.height,
                                      cmd->renderData.rectangle.cornerRadius.topLeft,
                                      ui_clay_color_to_draw_color(cmd->renderData.rectangle.backgroundColor.r, cmd->renderData.rectangle.backgroundColor.g,
                                                                  cmd->renderData.rectangle.backgroundColor.b, cmd->renderData.rectangle.backgroundColor.a));
            break;
        case CLAY_RENDER_COMMAND_TYPE_CUSTOM:
            renderer_draw_rounded_box(renderer, box.x, box.y, box.x + box.width, box.y + box.height,
                                      cmd->renderData.custom.cornerRadius.topLeft,
                                      ui_clay_color_to_draw_color(cmd->renderData.custom.backgroundColor.r, cmd->renderData.custom.backgroundColor.g,
                                                                  cmd->renderData.custom.backgroundColor.b, cmd->renderData.custom.backgroundColor.a));
            DrawIcon(renderer, (aabb) { .min = (vec2) { box.x, box.y }, .max = (vec2) { box.x + box.width, box.y + box.height } },
                     (enum icon_type)(intptr_t)cmd->renderData.custom.customData, 0xffffffffu, 0x9aa0abu, 0.f);
            break;
        case CLAY_RENDER_COMMAND_TYPE_BORDER:
            ui_draw_border(renderer, box, cmd->renderData.border);
            break;
        case CLAY_RENDER_COMMAND_TYPE_TEXT:
        {
            Clay_TextRenderData text = cmd->renderData.text;
            float line_height = renderer_text_line_height(renderer, ui_font(text.fontId), (float)text.fontSize);
            renderer_draw_text_view(renderer, box.x, box.y + (box.height - line_height) * 0.5f,
                                    text.stringContents.chars, (size_t)text.stringContents.length, ui_font(text.fontId), (float)text.fontSize,
                                    ui_clay_color_to_draw_color(text.textColor.r, text.textColor.g, text.textColor.b, text.textColor.a));
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START:
            renderer_set_cliprect(renderer, box.x, box.y, box.x + box.width, box.y + box.height);
            break;
        case CLAY_RENDER_COMMAND_TYPE_SCISSOR_END:
            renderer_pop_clip(renderer);
            break;
        default:
            break;
        }
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static Clay_Dimensions ui_measure_text(Clay_StringSlice text, Clay_TextElementConfig* config, void* user_data)
{
    struct renderer* renderer = (struct renderer*)user_data;
    Clay_Dimensions dimensions;
    dimensions.width = renderer_text_width_view(renderer, text.chars, (size_t)text.length, ui_font(config->fontId), (float)config->fontSize);
    dimensions.height = renderer_text_line_height(renderer, ui_font(config->fontId), (float)config->fontSize);
    return dimensions;
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_bind_measure_function(struct renderer* renderer)
{
    Clay_SetMeasureTextFunction(ui_measure_text, renderer);
}
