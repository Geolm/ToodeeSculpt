#define FLAG_IMPLEMENTATION
#include "../../third_party/flag.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../third_party/stb_image_write.h"

#include "headless.h"
#include "script.h"
#include "../app.h"
#include "../system/file_buffer.h"
#include "../system/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../third_party/vmem.h"

#define HEADLESS_FRAME_DELTA (1.f / 60.f)

struct png_writer
{
    uint8_t* buffer;
    size_t capacity;
    size_t offset;
    bool failed;
};

//-----------------------------------------------------------------------------------------------------------------------------
static void png_write_func(void* context, void* data, int size)
{
    struct png_writer* writer = (struct png_writer*)context;
    if (writer->offset + (size_t)size > writer->capacity)
    {
        writer->failed = true;
        return;
    }
    memcpy(writer->buffer + writer->offset, data, (size_t)size);
    writer->offset += (size_t)size;
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool write_png(const char* path, uint8_t* pixels, uint32_t width, uint32_t height, uint8_t* png_buffer, size_t png_capacity)
{
    for(uint32_t i = 0; i < width * height; ++i)
    {
        uint8_t red = pixels[i * 4];
        pixels[i * 4] = pixels[i * 4 + 2];
        pixels[i * 4 + 2] = red;
    }
    struct png_writer writer = { .buffer = png_buffer, .capacity = png_capacity, .offset = 0, .failed = false };
    if (!stbi_write_png_to_func(png_write_func, &writer, (int)width, (int)height, 4, pixels, 0) || writer.failed)
        return false;
    FILE* f = fopen(path, "wb");
    if (f == NULL)
        return false;
    size_t written = fwrite(writer.buffer, 1, writer.offset, f);
    fclose(f);
    return written == writer.offset;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void headless_render(struct app* app, uint8_t* pixels, bool capture)
{
    app_update_delta(app, NULL, HEADLESS_FRAME_DELTA, capture ? pixels : NULL);
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool headless_execute(struct app* app, const struct script_step* steps, uint32_t count, uint32_t width, uint32_t height,
                             uint8_t* pixels, uint8_t* png_buffer, size_t png_capacity, bool* captured_any)
{
    for(uint32_t i = 0; i < count; ++i)
    {
        const struct script_step* step = &steps[i];
        switch (step->type)
        {
        case script_step_mouse_move:
            app_on_mouse_move(app, (vec2) {step->x, step->y});
            headless_render(app, pixels, false);
            break;
        case script_step_mouse_down:
            app_on_mouse_move(app, (vec2) {step->x, step->y});
            app_on_mouse_button(app, step->button, 1, step->mods);
            headless_render(app, pixels, false);
            break;
        case script_step_mouse_up:
            app_on_mouse_move(app, (vec2) {step->x, step->y});
            app_on_mouse_button(app, step->button, 0, step->mods);
            headless_render(app, pixels, false);
            break;
        case script_step_mouse_scroll:
            app_on_mouse_scroll(app, step->x, step->y);
            headless_render(app, pixels, false);
            break;
        case script_step_key_down:
            app_on_key_event(app, (int)step->key, 1, step->mods);
            headless_render(app, pixels, false);
            break;
        case script_step_key_up:
            app_on_key_event(app, (int)step->key, 0, step->mods);
            headless_render(app, pixels, false);
            break;
        case script_step_char:
            app_on_char(app, step->char_code);
            headless_render(app, pixels, false);
            break;
        case script_step_frame:
            for(uint32_t frame = 0; frame < step->count; ++frame)
                headless_render(app, pixels, false);
            break;
        case script_step_screenshot:
            headless_render(app, pixels, true);
            if (!write_png(step->path, pixels, width, height, png_buffer, png_capacity))
            {
                log_error("headless: failed to write screenshot '%s'", step->path);
                return false;
            }
            *captured_any = true;
            break;
        case script_step_start_shape:
            editor_start_new_shape(&app->m_Editor, step->shape);
            headless_render(app, pixels, false);
            break;
        case script_step_select_index:
            editor_select_index(&app->m_Editor, step->index);
            headless_render(app, pixels, false);
            break;
        case script_step_set_smooth_blend:
            editor_set_smooth_blend(&app->m_Editor, step->value);
            headless_render(app, pixels, false);
            break;
        case script_step_set_show_grid:
            editor_set_show_grid(&app->m_Editor, step->value != 0.f);
            headless_render(app, pixels, false);
            break;
        case script_step_set_snap_to_grid:
            editor_set_snap_to_grid(&app->m_Editor, step->value != 0.f);
            headless_render(app, pixels, false);
            break;
        case script_step_undo:
            editor_undo(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_delete:
            editor_delete(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_copy:
            editor_copy(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_paste:
            editor_paste(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_new:
            editor_new(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_start_scale:
            editor_start_scale(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_start_rotate:
            editor_start_rotate(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_move_layer_up:
            editor_move_layer_up(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_move_layer_down:
            editor_move_layer_down(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        case script_step_commit_scene:
            editor_commit_scene(&app->m_Editor);
            headless_render(app, pixels, false);
            break;
        }
    }
    return true;
}

//-----------------------------------------------------------------------------------------------------------------------------
int headless_run(int argc, char* argv[])
{
    flag_bool("headless", false, "run headless: execute -script and write screenshots, then exit");
    char** script_path = flag_str("script", NULL, "JSON script file to execute");
    char** screenshot_path = flag_str("screenshot", NULL, "output PNG written after the last step if the script captures nothing");
    uint64_t* width = flag_uint64("width", 1280, "framebuffer width");
    uint64_t* height = flag_uint64("height", 720, "framebuffer height");

    for(int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            flag_print_options(stdout);
            return 0;
        }
    }

    if (!flag_parse(argc, argv))
    {
        flag_print_error(stderr);
        return 2;
    }
    if (script_path == NULL || *script_path == NULL)
    {
        fprintf(stderr, "usage: ToodeeSculpt -headless -script <path.json> [-screenshot <path.png>] [-width 1280] [-height 720]\n");
        return 2;
    }
    if (*width == 0 || *height == 0 || *width > 4096 || *height > 4096)
    {
        log_error("headless: width and height must be between 1 and 4096");
        return 2;
    }

    struct linear_allocator arena;
    if (!linear_init(&arena, 256 * 1024))
    {
        log_error("headless: cannot initialize script arena");
        return 1;
    }
    char* script_data = (char*)linear_alloc(&arena, 128 * 1024);
    struct script_step* steps = (struct script_step*)linear_alloc(&arena, sizeof(struct script_step) * SCRIPT_MAX_STEPS);
    if (script_data == NULL || steps == NULL)
    {
        log_error("headless: cannot allocate script data");
        linear_release(&arena);
        return 1;
    }
    size_t script_size = 0;
    if (!read_file(*script_path, script_data, 128 * 1024, &script_size))
    {
        log_error("headless: cannot read script '%s'", *script_path);
        linear_release(&arena);
        return 1;
    }
    uint32_t step_count = 0;
    if (!script_parse(script_data, script_size, steps, &step_count))
    {
        linear_release(&arena);
        return 1;
    }

    struct app* app = (struct app*)linear_alloc(&arena, sizeof(struct app));
    if (app == NULL)
    {
        log_error("headless: cannot allocate app");
        linear_release(&arena);
        return 1;
    }
    app_init(app, NULL, (uint32_t)*width, (uint32_t)*height);

    uint32_t pixel_count = (uint32_t)(*width * *height);
    struct linear_allocator buffers;
    if (!linear_init(&buffers, (size_t)pixel_count * 4 + (size_t)pixel_count * 6 + 1024))
    {
        log_error("headless: cannot initialize pixel buffers");
        app_terminate(app);
        linear_release(&arena);
        return 1;
    }
    uint8_t* pixels = (uint8_t*)linear_alloc(&buffers, (size_t)pixel_count * 4);
    uint8_t* png_buffer = (uint8_t*)linear_alloc(&buffers, (size_t)pixel_count * 6 + 1024);
    if (pixels == NULL || png_buffer == NULL)
    {
        log_error("headless: cannot allocate pixel buffers");
        app_terminate(app);
        linear_release(&arena);
        linear_release(&buffers);
        return 1;
    }

    bool captured_any = false;
    bool ok = headless_execute(app, steps, step_count, (uint32_t)*width, (uint32_t)*height, pixels, png_buffer, (size_t)pixel_count * 6 + 1024, &captured_any);
    if (ok && screenshot_path != NULL && *screenshot_path != NULL && !captured_any)
    {
        headless_render(app, pixels, true);
        ok = write_png(*screenshot_path, pixels, (uint32_t)*width, (uint32_t)*height, png_buffer, (size_t)pixel_count * 6 + 1024);
    }

    app_terminate(app);
    linear_release(&arena);
    linear_release(&buffers);
    return ok ? 0 : 1;
}
