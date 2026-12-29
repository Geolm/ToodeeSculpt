#include "../third_party/greatest.h"
#include "../third_party/sokol_app.h"
#include "../src/editor/editor_api.h"
#include "../src/editor/primitive_editor.h"

static aabb test_zone(void)
{
    return (aabb) { .min = (vec2) {380.f, 120.f}, .max = (vec2) {1560.f, 1080.f} };
}

static void click(struct editor* e, float x, float y)
{
    editor_on_mouse_move(e, (vec2) {x, y});
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 1, 0);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
}

static void move_to(struct editor* e, float x, float y)
{
    editor_on_mouse_move(e, (vec2) {x, y});
}

//-----------------------------------------------------------------------------------------------------------------------------
static void click_with_mods(struct editor* e, float x, float y, uint32_t mods)
{
    move_to(e, x, y);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 1, mods);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void drag_with_mods(struct editor* e, float x0, float y0, float x1, float y1, uint32_t mods)
{
    move_to(e, x0, y0);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 1, mods);
    move_to(e, x1, y1);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void ctrl_drag(struct editor* e, float x0, float y0, float x1, float y1)
{
    move_to(e, x0, y0);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 1, SAPP_MODIFIER_CTRL);
    move_to(e, x1, y1);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void shift_drag(struct editor* e, float x0, float y0, float x1, float y1)
{
    move_to(e, x0, y0);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 1, SAPP_MODIFIER_SHIFT);
    move_to(e, x1, y1);
    editor_on_mouse_button(e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
}

static void create_disc(struct editor* e, float x, float y, float radius)
{
    editor_start_new_shape(e, shape_disc);
    click(e, x, y);
    move_to(e, x + radius, y);
    click(e, x + radius, y);
}

TEST editor_creates_disc(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 60.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT(editor_is_idle(&e));
    ASSERT_EQ(0, editor_get_selected_index(&e));
    struct primitive* disc = editor_get_selected_primitive(&e);
    ASSERT(disc != NULL);
    ASSERT(disc->shape == shape_disc);
    ASSERT(vec2_equal(disc->points[0], (vec2) {700.f, 400.f}));
    ASSERT_IN_RANGE(60.f, disc->roundness, 1e-4f);
    editor_draw(&e, NULL);
    editor_terminate(&e);
    PASS();
}

TEST editor_creates_box_with_width_and_roundness(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_oriented_box);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    move_to(&e, 700.f, 350.f);
    click(&e, 700.f, 350.f);
    move_to(&e, 730.f, 350.f);
    click(&e, 730.f, 350.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    struct primitive* box = editor_get_selected_primitive(&e);
    ASSERT(box->shape == shape_oriented_box);
    ASSERT_IN_RANGE(100.f, box->width, 1e-4f);
    ASSERT_IN_RANGE(30.f, box->roundness, 1e-4f);
    editor_terminate(&e);
    PASS();
}

TEST editor_creates_triangle_ellipse_and_pie(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_triangle);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    click(&e, 500.f, 500.f);
    move_to(&e, 530.f, 500.f);
    click(&e, 530.f, 500.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT(editor_get_selected_primitive(&e)->shape == shape_triangle);
    editor_new(&e);
    editor_start_new_shape(&e, shape_oriented_ellipse);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    move_to(&e, 700.f, 340.f);
    click(&e, 700.f, 340.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT(editor_get_selected_primitive(&e)->shape == shape_oriented_ellipse);
    editor_new(&e);
    editor_start_new_shape(&e, shape_pie);
    click(&e, 700.f, 400.f);
    click(&e, 800.f, 400.f);
    move_to(&e, 700.f, 500.f);
    click(&e, 700.f, 500.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    struct primitive* pie = editor_get_selected_primitive(&e);
    ASSERT(pie->shape == shape_pie);
    ASSERT(pie->radius > 0.f);
    editor_terminate(&e);
    PASS();
}

TEST editor_creates_arc_spline_and_trapezoid(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_arc);
    click(&e, 600.f, 400.f);
    click(&e, 700.f, 300.f);
    click(&e, 800.f, 400.f);
    move_to(&e, 820.f, 400.f);
    click(&e, 820.f, 400.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT(editor_get_selected_primitive(&e)->shape == shape_arc);
    ASSERT(editor_get_selected_primitive(&e)->radius > 0.f);
    editor_new(&e);
    editor_start_new_shape(&e, shape_spline);
    click(&e, 500.f, 300.f);
    click(&e, 600.f, 500.f);
    click(&e, 800.f, 500.f);
    click(&e, 900.f, 300.f);
    move_to(&e, 920.f, 300.f);
    click(&e, 920.f, 300.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT_EQ(6, editor_get_selected_primitive(&e)->num_arcs);
    editor_new(&e);
    editor_start_new_shape(&e, shape_trapezoid);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    move_to(&e, 700.f, 340.f);
    click(&e, 700.f, 340.f);
    move_to(&e, 700.f, 360.f);
    click(&e, 700.f, 360.f);
    move_to(&e, 730.f, 360.f);
    click(&e, 730.f, 360.f);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    ASSERT(editor_get_selected_primitive(&e)->shape == shape_trapezoid);
    editor_terminate(&e);
    PASS();
}

TEST editor_click_outside_zone_aborts_creation(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_disc);
    click(&e, 100.f, 50.f);
    ASSERT_EQ(0, editor_get_primitive_count(&e));
    editor_terminate(&e);
    PASS();
}

TEST editor_selects_and_clears_selection(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    ASSERT(editor_has_selection(&e));
    click(&e, 1400.f, 900.f);
    ASSERT(!editor_has_selection(&e));
    ASSERT_EQ(INVALID_INDEX, editor_get_selected_index(&e));
    click(&e, 700.f, 400.f);
    ASSERT(editor_has_selection(&e));
    ASSERT_EQ(0, editor_get_selected_index(&e));
    editor_terminate(&e);
    PASS();
}

TEST editor_moves_selected_primitive(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    move_to(&e, 700.f, 400.f);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 1, 0);
    move_to(&e, 720.f, 420.f);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
    struct primitive* disc = editor_get_selected_primitive(&e);
    ASSERT(vec2_equal(disc->points[0], (vec2) {720.f, 420.f}));
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_shift_drag_changes_roundness(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    move_to(&e, 720.f, 400.f);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 1, SAPP_MODIFIER_SHIFT);
    move_to(&e, 740.f, 400.f);
    ASSERT_IN_RANGE(50.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    move_to(&e, 710.f, 400.f);
    ASSERT_IN_RANGE(20.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
    ASSERT(vec2_equal(editor_get_selected_primitive(&e)->points[0], (vec2) {700.f, 400.f}));
    ASSERT_IN_RANGE(20.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(30.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_ctrl_drag_changes_primary_dimensions(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    ctrl_drag(&e, 720.f, 400.f, 740.f, 400.f);
    ASSERT_IN_RANGE(50.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(30.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);

    editor_new(&e);
    editor_start_new_shape(&e, shape_oriented_box);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    move_to(&e, 700.f, 350.f);
    click(&e, 700.f, 350.f);
    move_to(&e, 730.f, 350.f);
    click(&e, 730.f, 350.f);
    ctrl_drag(&e, 600.f, 300.f, 620.f, 300.f);
    ASSERT_IN_RANGE(120.f, editor_get_selected_primitive(&e)->width, 1e-4f);
    ASSERT_IN_RANGE(30.f, editor_get_selected_primitive(&e)->roundness, 1e-4f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(100.f, editor_get_selected_primitive(&e)->width, 1e-4f);

    editor_new(&e);
    editor_start_new_shape(&e, shape_pie);
    click(&e, 700.f, 400.f);
    click(&e, 800.f, 400.f);
    move_to(&e, 700.f, 500.f);
    click(&e, 700.f, 500.f);
    float initial_aperture = editor_get_selected_primitive(&e)->aperture;
    ctrl_drag(&e, 750.f, 400.f, 760.f, 400.f);
    ASSERT_IN_RANGE(initial_aperture + 0.1f, editor_get_selected_primitive(&e)->aperture, 1e-4f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(initial_aperture, editor_get_selected_primitive(&e)->aperture, 1e-4f);
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_shift_drag_scales_round_shapes(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_oriented_ellipse);
    click(&e, 500.f, 300.f);
    click(&e, 700.f, 300.f);
    move_to(&e, 700.f, 340.f);
    click(&e, 700.f, 340.f);
    shift_drag(&e, 600.f, 300.f, 620.f, 300.f);
    struct primitive* ellipse = editor_get_selected_primitive(&e);
    ASSERT(vec2_similar(ellipse->points[0], (vec2) {480.f, 300.f}, 1e-3f));
    ASSERT(vec2_similar(ellipse->points[1], (vec2) {720.f, 300.f}, 1e-3f));
    ASSERT_IN_RANGE(96.f, ellipse->width, 1e-3f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(80.f, editor_get_selected_primitive(&e)->width, 1e-3f);

    editor_new(&e);
    editor_start_new_shape(&e, shape_pie);
    click(&e, 700.f, 400.f);
    click(&e, 800.f, 400.f);
    move_to(&e, 700.f, 500.f);
    click(&e, 700.f, 500.f);
    float pie_aperture = editor_get_selected_primitive(&e)->aperture;
    shift_drag(&e, 750.f, 400.f, 770.f, 400.f);
    struct primitive* pie = editor_get_selected_primitive(&e);
    ASSERT(vec2_similar(pie->points[0], (vec2) {700.f, 400.f}, 1e-3f));
    ASSERT(vec2_similar(pie->points[1], (vec2) {820.f, 400.f}, 1e-3f));
    ASSERT_IN_RANGE(120.f, pie->radius, 1e-2f);
    ASSERT_IN_RANGE(pie_aperture, pie->aperture, 1e-4f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(100.f, editor_get_selected_primitive(&e)->radius, 1e-2f);

    editor_new(&e);
    editor_start_new_shape(&e, shape_arc);
    click(&e, 600.f, 400.f);
    click(&e, 700.f, 300.f);
    click(&e, 800.f, 500.f);
    move_to(&e, 820.f, 500.f);
    click(&e, 820.f, 500.f);
    struct primitive* arc = editor_get_selected_primitive(&e);
    float initial_radius = arc->radius;
    float arc_aperture = arc->aperture;
    vec2 arc_center = arc->center;
    float start_x = arc->points[0].x;
    float start_y = arc->points[0].y;
    shift_drag(&e, start_x, start_y, start_x + 20.f, start_y);
    ASSERT_IN_RANGE(initial_radius + 20.f, arc->radius, 1e-2f);
    ASSERT_IN_RANGE(arc_aperture, arc->aperture, 1e-3f);
    ASSERT(vec2_similar(arc->center, arc_center, 1e-2f));
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_IN_RANGE(initial_radius, editor_get_selected_primitive(&e)->radius, 1e-2f);
    editor_terminate(&e);
    PASS();
}

TEST editor_undo_delete_and_key_shortcut(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, 0);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(0, editor_get_primitive_count(&e));
    create_disc(&e, 700.f, 400.f, 30.f);
    editor_delete(&e);
    ASSERT_EQ(0, editor_get_primitive_count(&e));
    editor_terminate(&e);
    PASS();
}

TEST editor_copy_paste_offsets_to_mouse(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    editor_copy(&e);
    move_to(&e, 900.f, 500.f);
    editor_paste(&e);
    ASSERT_EQ(2, editor_get_primitive_count(&e));
    struct primitive* pasted = editor_get_selected_primitive(&e);
    ASSERT(vec2_equal(pasted->points[0], (vec2) {900.f, 500.f}));
    editor_terminate(&e);
    PASS();
}

TEST editor_layer_up_and_down_reorders(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);
    create_disc(&e, 900.f, 400.f, 30.f);
    editor_select_index(&e, 0);
    editor_move_layer_up(&e);
    ASSERT_EQ(1, editor_get_selected_index(&e));
    ASSERT(vec2_equal(editor_get_selected_primitive(&e)->points[0], (vec2) {700.f, 400.f}));
    editor_move_layer_down(&e);
    ASSERT_EQ(0, editor_get_selected_index(&e));
    ASSERT(vec2_equal(editor_get_selected_primitive(&e)->points[0], (vec2) {700.f, 400.f}));
    editor_terminate(&e);
    PASS();
}

TEST editor_rotates_selected_triangle(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_triangle);
    click(&e, 500.f, 300.f);
    click(&e, 610.f, 300.f);
    click(&e, 500.f, 410.f);
    move_to(&e, 530.f, 410.f);
    click(&e, 530.f, 410.f);
    editor_start_rotate(&e);
    move_to(&e, 536.6667f, 623.3333f);
    click(&e, 536.6667f, 623.3333f);
    struct primitive* triangle = editor_get_selected_primitive(&e);
    ASSERT_IN_RANGE(573.3333f, triangle->points[0].x, 1e-3f);
    ASSERT_IN_RANGE(300.f, triangle->points[0].y, 1e-3f);
    editor_terminate(&e);
    PASS();
}

TEST editor_scales_selected_box(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_start_new_shape(&e, shape_oriented_box);
    click(&e, 500.f, 300.f);
    click(&e, 610.f, 300.f);
    move_to(&e, 610.f, 340.f);
    click(&e, 610.f, 340.f);
    move_to(&e, 640.f, 340.f);
    click(&e, 640.f, 340.f);
    editor_start_scale(&e);
    move_to(&e, 758.f, 340.f);
    click(&e, 758.f, 340.f);
    struct primitive* box = editor_get_selected_primitive(&e);
    ASSERT(vec2_equal(box->points[0], (vec2) {445.f, 300.f}));
    ASSERT(vec2_equal(box->points[1], (vec2) {665.f, 300.f}));
    editor_terminate(&e);
    PASS();
}

TEST editor_facade_getters_and_setters(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_set_smooth_blend(&e, 2.5f);
    ASSERT_IN_RANGE(2.5f, editor_get_smooth_blend(&e), 1e-6f);
    editor_set_global_outline(&e, true);
    ASSERT(editor_get_global_outline(&e));
    editor_set_show_grid(&e, true);
    ASSERT(editor_get_show_grid(&e));
    editor_set_grid_subdivision(&e, 10.f);
    ASSERT_IN_RANGE(10.f, editor_get_grid_subdivision(&e), 1e-6f);
    editor_set_culling_debug(&e, true);
    ASSERT(editor_get_culling_debug(&e));
    editor_set_aabb_debug(&e, true);
    ASSERT(editor_get_aabb_debug(&e));
    ASSERT(!editor_is_popup_open(&e));
    editor_dismiss_popup(&e);
    ASSERT(!editor_is_popup_open(&e));
    editor_commit_scene(&e);
    editor_terminate(&e);
    PASS();
}

TEST editor_grid_snap_rounds_click_positions(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    editor_set_snap_to_grid(&e, true);
    editor_start_new_shape(&e, shape_disc);
    click(&e, 701.f, 401.f);
    move_to(&e, 731.f, 401.f);
    click(&e, 731.f, 401.f);
    struct primitive* disc = editor_get_selected_primitive(&e);
    ASSERT(vec2_equal(disc->points[0], (vec2) {675.f, 408.f}));
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_cmd_click_toggles_multiple_selection(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 600.f, 400.f, 30.f);
    create_disc(&e, 900.f, 400.f, 30.f);

    click_with_mods(&e, 600.f, 400.f, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    ASSERT(editor_is_index_selected(&e, 0));
    ASSERT(editor_is_index_selected(&e, 1));
    ASSERT(editor_get_selected_primitive(&e) == NULL);

    click_with_mods(&e, 900.f, 400.f, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(1, editor_get_selection_count(&e));
    ASSERT_EQ(0, editor_get_selected_index(&e));

    click_with_mods(&e, 900.f, 400.f, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    click(&e, 900.f, 400.f);
    ASSERT_EQ(1, editor_get_selection_count(&e));
    ASSERT_EQ(1, editor_get_selected_index(&e));

    click(&e, 1400.f, 900.f);
    ASSERT_EQ(0, editor_get_selection_count(&e));
    ASSERT(!editor_has_selection(&e));
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_marquee_selects_intersecting_shapes(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 500.f, 300.f, 20.f);
    create_disc(&e, 800.f, 300.f, 20.f);
    create_disc(&e, 1200.f, 900.f, 20.f);

    move_to(&e, 400.f, 200.f);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 1, 0);
    move_to(&e, 1000.f, 500.f);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    editor_draw(&e, NULL);
    editor_on_mouse_button(&e, SAPP_MOUSEBUTTON_LEFT, 0, 0);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    ASSERT(editor_is_index_selected(&e, 0));
    ASSERT(editor_is_index_selected(&e, 1));
    ASSERT(!editor_is_index_selected(&e, 2));

    drag_with_mods(&e, 1000.f, 500.f, 400.f, 200.f, 0);
    ASSERT_EQ(2, editor_get_selection_count(&e));

    drag_with_mods(&e, 400.f, 200.f, 500.f, 300.f, 0);
    ASSERT_EQ(1, editor_get_selection_count(&e));
    ASSERT(editor_is_index_selected(&e, 0));

    drag_with_mods(&e, 400.f, 200.f, 520.f, 280.f, 0);
    ASSERT_EQ(1, editor_get_selection_count(&e));
    ASSERT(editor_is_index_selected(&e, 0));
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_moves_and_undoes_multiple_selection(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 600.f, 400.f, 30.f);
    create_disc(&e, 900.f, 400.f, 30.f);
    click_with_mods(&e, 600.f, 400.f, SAPP_MODIFIER_SUPER);
    vec2 first_position = plist_get(0)->points[0];
    vec2 second_position = plist_get(1)->points[0];

    drag_with_mods(&e, 600.f, 400.f, 620.f, 430.f, 0);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    ASSERT(vec2_equal(plist_get(0)->points[0], (vec2) {620.f, 430.f}));
    ASSERT(vec2_equal(plist_get(1)->points[0], (vec2) {920.f, 430.f}));

    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(2, editor_get_selection_count(&e));
    ASSERT(vec2_equal(plist_get(0)->points[0], first_position));
    ASSERT(vec2_equal(plist_get(1)->points[0], second_position));
    editor_terminate(&e);
    PASS();
}

//-----------------------------------------------------------------------------------------------------------------------------
TEST editor_alt_drag_duplicates_shape(void)
{
    struct editor e;
    editor_init(&e, test_zone(), ".");
    create_disc(&e, 700.f, 400.f, 30.f);

    drag_with_mods(&e, 700.f, 400.f, 720.f, 420.f, SAPP_MODIFIER_ALT);
    ASSERT_EQ(2, editor_get_primitive_count(&e));
    ASSERT(vec2_equal(plist_get(0)->points[0], (vec2) {700.f, 400.f}));
    ASSERT(vec2_equal(plist_get(1)->points[0], (vec2) {720.f, 420.f}));

    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(2, editor_get_primitive_count(&e));
    ASSERT(vec2_equal(plist_get(1)->points[0], (vec2) {700.f, 400.f}));
    editor_on_key_event(&e, SAPP_KEYCODE_Z, 1, SAPP_MODIFIER_SUPER);
    ASSERT_EQ(1, editor_get_primitive_count(&e));
    editor_terminate(&e);
    PASS();
}

SUITE(editor_suite)
{
    RUN_TEST(editor_creates_disc);
    RUN_TEST(editor_creates_box_with_width_and_roundness);
    RUN_TEST(editor_creates_triangle_ellipse_and_pie);
    RUN_TEST(editor_creates_arc_spline_and_trapezoid);
    RUN_TEST(editor_click_outside_zone_aborts_creation);
    RUN_TEST(editor_selects_and_clears_selection);
    RUN_TEST(editor_moves_selected_primitive);
    RUN_TEST(editor_shift_drag_changes_roundness);
    RUN_TEST(editor_ctrl_drag_changes_primary_dimensions);
    RUN_TEST(editor_shift_drag_scales_round_shapes);
    RUN_TEST(editor_undo_delete_and_key_shortcut);
    RUN_TEST(editor_copy_paste_offsets_to_mouse);
    RUN_TEST(editor_layer_up_and_down_reorders);
    RUN_TEST(editor_grid_snap_rounds_click_positions);
    RUN_TEST(editor_rotates_selected_triangle);
    RUN_TEST(editor_scales_selected_box);
    RUN_TEST(editor_cmd_click_toggles_multiple_selection);
    RUN_TEST(editor_marquee_selects_intersecting_shapes);
    RUN_TEST(editor_moves_and_undoes_multiple_selection);
    RUN_TEST(editor_alt_drag_duplicates_shape);
    RUN_TEST(editor_facade_getters_and_setters);
}
