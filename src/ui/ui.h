#ifndef __UI__H__
#define __UI__H__

#include <stdint.h>
#include <stdbool.h>
#include "../../third_party/vmem.h"
#include "../renderer/renderer.h"

struct renderer;
struct ui_context;

#ifdef __cplusplus
extern "C" {
#endif

// Creates the Clay context from a caller-provided allocator. The renderer is only used for
// text measurement and drawing, and may be NULL for tests that never draw a frame.
struct ui_context* ui_init(struct linear_allocator* alloc, struct renderer* renderer);

// Stores the pointer state used by the next ui_draw_chrome() call. Coordinates are in canvas units.
void ui_update_pointer(struct ui_context* ui, float x, float y, bool pointer_down);

// Packs Clay float channels (conventionally 0-255) into an onedraw draw_color.
uint32_t ui_clay_color_to_draw_color(float r, float g, float b, float a);

#ifdef __cplusplus
}
#endif

#endif
