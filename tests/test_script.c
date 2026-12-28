#include "../third_party/greatest.h"
#include <string.h>
#include "../third_party/sokol_app.h"
#include "../src/headless/script.h"

static bool parse_text(const char* text, struct script_step* steps, uint32_t* count)
{
    char buffer[4096];
    strncpy(buffer, text, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    return script_parse(buffer, strlen(buffer), steps, count);
}

TEST script_parse_disc_flow(void)
{
    struct script_step steps[SCRIPT_MAX_STEPS];
    uint32_t count = 0;
    ASSERT(parse_text(
        "{\"version\": 1, \"steps\": ["
        "{\"type\": \"start_shape\", \"shape\": \"disc\"},"
        "{\"type\": \"mouse_move\", \"x\": 700.0, \"y\": 400.0},"
        "{\"type\": \"mouse_down\", \"x\": 700.0, \"y\": 400.0, \"button\": \"left\"},"
        "{\"type\": \"mouse_up\", \"x\": 700.0, \"y\": 400.0, \"button\": \"left\"},"
        "{\"type\": \"screenshot\", \"path\": \"out.png\"}]}",
        steps, &count));
    ASSERT_EQ(5, count);
    ASSERT(steps[0].type == script_step_start_shape);
    ASSERT(steps[0].shape == shape_disc);
    ASSERT(steps[1].type == script_step_mouse_move);
    ASSERT_IN_RANGE(700.f, steps[1].x, 1e-6f);
    ASSERT_IN_RANGE(400.f, steps[1].y, 1e-6f);
    ASSERT(steps[2].type == script_step_mouse_down);
    ASSERT(steps[2].button == SAPP_MOUSEBUTTON_LEFT);
    ASSERT(steps[3].type == script_step_mouse_up);
    ASSERT(steps[4].type == script_step_screenshot);
    ASSERT_STR_EQ("out.png", steps[4].path);
    PASS();
}

TEST script_parse_modifiers_and_keys(void)
{
    struct script_step steps[SCRIPT_MAX_STEPS];
    uint32_t count = 0;
    ASSERT(parse_text(
        "{\"steps\": ["
        "{\"type\": \"key_down\", \"key\": \"z\", \"mods\": [\"super\"]},"
        "{\"type\": \"key_up\", \"key\": \"z\", \"mods\": [\"super\"]},"
        "{\"type\": \"mouse_down\", \"x\": 1.0, \"y\": 2.0, \"button\": \"right\", \"mods\": [\"ctrl\", \"shift\"]},"
        "{\"type\": \"frame\"},"
        "{\"type\": \"frame\", \"count\": 3},"
        "{\"type\": \"set_smooth_blend\", \"value\": 2.5},"
        "{\"type\": \"set_show_grid\", \"value\": 1}]}",
        steps, &count));
    ASSERT_EQ(7, count);
    ASSERT(steps[0].type == script_step_key_down);
    ASSERT(steps[0].key == SAPP_KEYCODE_Z);
    ASSERT_EQ(SAPP_MODIFIER_SUPER, steps[0].mods);
    ASSERT(steps[2].button == SAPP_MOUSEBUTTON_RIGHT);
    ASSERT_EQ(SAPP_MODIFIER_CTRL | SAPP_MODIFIER_SHIFT, steps[2].mods);
    ASSERT_EQ(1, steps[3].count);
    ASSERT_EQ(3, steps[4].count);
    ASSERT_IN_RANGE(2.5f, steps[5].value, 1e-6f);
    ASSERT_IN_RANGE(1.f, steps[6].value, 1e-6f);
    PASS();
}

TEST script_parse_all_shape_names(void)
{
    struct script_step steps[SCRIPT_MAX_STEPS];
    uint32_t count = 0;
    ASSERT(parse_text(
        "{\"steps\": ["
        "{\"type\": \"start_shape\", \"shape\": \"box\"},"
        "{\"type\": \"start_shape\", \"shape\": \"ellipse\"},"
        "{\"type\": \"start_shape\", \"shape\": \"triangle\"},"
        "{\"type\": \"start_shape\", \"shape\": \"pie\"},"
        "{\"type\": \"start_shape\", \"shape\": \"arc\"},"
        "{\"type\": \"start_shape\", \"shape\": \"spline\"},"
        "{\"type\": \"start_shape\", \"shape\": \"trapezoid\"}]}",
        steps, &count));
    ASSERT_EQ(7, count);
    ASSERT(steps[0].shape == shape_oriented_box);
    ASSERT(steps[1].shape == shape_oriented_ellipse);
    ASSERT(steps[2].shape == shape_triangle);
    ASSERT(steps[3].shape == shape_pie);
    ASSERT(steps[4].shape == shape_arc);
    ASSERT(steps[5].shape == shape_spline);
    ASSERT(steps[6].shape == shape_trapezoid);
    PASS();
}

TEST script_parse_rejects_invalid_documents(void)
{
    struct script_step steps[SCRIPT_MAX_STEPS];
    uint32_t count = 0;
    ASSERT(!parse_text("[1, 2]", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"teleport\"}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"x\": 1.0}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"start_shape\"}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"start_shape\", \"shape\": \"hexagon\"}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"screenshot\"}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"key_down\", \"key\": \"fubar\"}]}", steps, &count));
    ASSERT(!parse_text("{\"steps\": [{\"type\": \"mouse_down\"", steps, &count));
    PASS();
}

SUITE(script_suite)
{
    RUN_TEST(script_parse_disc_flow);
    RUN_TEST(script_parse_modifiers_and_keys);
    RUN_TEST(script_parse_all_shape_names);
    RUN_TEST(script_parse_rejects_invalid_documents);
}
