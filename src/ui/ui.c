#define CLAY_IMPLEMENTATION
#include "../../third_party/clay.h"

#include "ui.h"
#include "ui_internal.h"
#include "../system/log.h"
#include <stdio.h>
#include <string.h>

uint32_t ui_clay_color_to_draw_color(float r, float g, float b, float a)
{
    return draw_color_rgba((uint8_t)r, (uint8_t)g, (uint8_t)b, (uint8_t)a);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ui_clay_error(Clay_ErrorData error)
{
    char buffer[256];
    int32_t length = error.errorText.length;
    if (length > (int32_t)sizeof(buffer) - 1)
        length = (int32_t)sizeof(buffer) - 1;
    memcpy(buffer, error.errorText.chars, (size_t)length);
    buffer[length] = '\0';
    log_error("clay: %s", buffer);
}

//-----------------------------------------------------------------------------------------------------------------------------
struct ui_context* ui_init(struct linear_allocator* alloc, struct renderer* renderer)
{
    struct ui_context* ui = (struct ui_context*)linear_alloc(alloc, sizeof(*ui));
    if (ui == NULL)
        return NULL;

    Clay_SetCurrentContext(NULL); // previous context, if any, lives in a released arena
    uint32_t memory_size = Clay_MinMemorySize();
    void* clay_memory = linear_alloc(alloc, memory_size);
    if (clay_memory == NULL)
        return NULL;

    ui->renderer = renderer;
    ui->pointer_x = 0.f;
    ui->pointer_y = 0.f;
    ui->pointer_down = false;
    ui->pointer_pressed_this_frame = false;
    ui->pointer_released_this_frame = false;
    ui->slider_drag_id = 0;
    ui->slider_dragging = false;
    ui->menu_open = 0;
    ui->options_open = true;
    ui->text_buffer_next = 0;

    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(memory_size, clay_memory);
    Clay_Initialize(arena, (Clay_Dimensions) { .width = (float)RENDERER_CANVAS_WIDTH, .height = RENDERER_CANVAS_HEIGHT },
                    (Clay_ErrorHandler) { .errorHandlerFunction = ui_clay_error, .userData = NULL });
    return ui;
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_toggle_options(struct ui_context* ui)
{
    ui->options_open = !ui->options_open;
    ui->menu_open = 0;
}

//-----------------------------------------------------------------------------------------------------------------------------
void ui_update_pointer(struct ui_context* ui, float x, float y, bool pointer_down)
{
    ui->pointer_pressed_this_frame = pointer_down && !ui->pointer_down;
    ui->pointer_released_this_frame = !pointer_down && ui->pointer_down;
    ui->pointer_x = x;
    ui->pointer_y = y;
    ui->pointer_down = pointer_down;
}

//-----------------------------------------------------------------------------------------------------------------------------
