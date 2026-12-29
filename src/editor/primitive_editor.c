#include "../renderer/renderer.h"
#include "../mouse_cursors.h"
#include "../../third_party/sokol_app.h"
#include "../system/palettes.h"
#include "../system/point_in.h"
#include "../system/undo.h"
#include "primitive_editor.h"
#include "tds.h"

#include <assert.h>
#include <string.h>

#define UNUSED_VARIABLE(a) (void)(a)

struct palette primitive_palette;

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_init(struct primitive_editor* self, aabb zone, struct undo_context* undo)
{
    memset(self, 0, sizeof(*self));
    plist_init(PRIMITIVE_LIST_CAPACITY);
    self->m_EditionZone = zone;
    self->m_pUndoContext = undo;
    self->m_SnapToGrid = false;
    self->m_GridSubdivision = 20.f;
    self->m_AABBDebug = false;
    self->m_PointColor = draw_color_rgb(0x10e010, 128);
    self->m_SelectedPrimitiveColor = draw_color_rgb(0x101020, 128);
    self->m_HoveredPrimitiveColor = draw_color_rgb(0x101020, 64);
    self->m_GlobalOutline = 0;
    palette_default(&primitive_palette);
    primitive_editor_new(self);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_new(struct primitive_editor* self)
{
    self->m_CurrentState = primitive_editor_idle;
    self->m_CurrentPoint = 0;
    self->m_SmoothBlend = VEC2_SQR2;
    plist_clear();
    primitive_editor_set_selected_primitive(self, INVALID_INDEX);
    primitive_set_invalid(&self->m_CopiedPrimitive);
    self->m_pGrabbedPoint = NULL;
    self->m_PressedPrimitiveIndex = INVALID_INDEX;
    self->m_DragMoved = false;
    primitive_editor_undo_snapshot(self);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_sync_primary(struct primitive_editor* self)
{
    self->m_SelectedPrimitiveIndex = self->m_MultipleSelectionCount > 0 ? self->m_MultipleSelection[0] : INVALID_INDEX;
}

//-----------------------------------------------------------------------------------------------------------------------------
static uint32_t primitive_editor_pick_primitive(struct primitive_editor const* self)
{
    for (uint32_t i = plist_size(); i > 0; --i)
    {
        uint32_t index = i - 1;
        if (primitive_test_mouse_cursor(plist_get(index), self->m_MousePosition, true))
            return index;
    }
    return INVALID_INDEX;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_toggle_selection(struct primitive_editor* self, uint32_t index)
{
    if (index >= plist_size())
        return;

    for (uint32_t i = 0; i < self->m_MultipleSelectionCount; ++i)
    {
        if (self->m_MultipleSelection[i] == index)
        {
            for (uint32_t j = i + 1; j < self->m_MultipleSelectionCount; ++j)
                self->m_MultipleSelection[j - 1] = self->m_MultipleSelection[j];
            --self->m_MultipleSelectionCount;
            primitive_editor_sync_primary(self);
            return;
        }
    }

    if (self->m_MultipleSelectionCount >= PRIMITIVE_LIST_CAPACITY)
        return;
    self->m_MultipleSelection[self->m_MultipleSelectionCount++] = index;
    primitive_editor_sync_primary(self);
}

//-----------------------------------------------------------------------------------------------------------------------------
static aabb primitive_editor_marquee_box(struct primitive_editor const* self)
{
    return (aabb) { .min = vec2_min(self->m_StartingPoint, self->m_MousePosition),
                    .max = vec2_max(self->m_StartingPoint, self->m_MousePosition) };
}

//-----------------------------------------------------------------------------------------------------------------------------
static bool primitive_editor_aabb_contains(aabb outer, aabb inner)
{
    return inner.min.x >= outer.min.x && inner.min.y >= outer.min.y && inner.max.x <= outer.max.x && inner.max.y <= outer.max.y;
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_select_marquee(struct primitive_editor* self)
{
    aabb box = primitive_editor_marquee_box(self);
    self->m_MultipleSelectionCount = 0;
    for (uint32_t i = 0; i < plist_size(); ++i)
    {
        if (primitive_editor_aabb_contains(box, plist_get(i)->aabb))
            self->m_MultipleSelection[self->m_MultipleSelectionCount++] = i;
    }
    primitive_editor_sync_primary(self);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_on_key_event(struct primitive_editor* self, int key, int action, uint32_t mods)
{
    UNUSED_VARIABLE(self);
    UNUSED_VARIABLE(key);
    UNUSED_VARIABLE(action);
    UNUSED_VARIABLE(mods);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_on_mouse_move(struct primitive_editor* self, vec2 pos)
{
    if ((self->m_CurrentState == primitive_editor_adding_points || self->m_CurrentState == primitive_editor_moving_point) && self->m_SnapToGrid)
    {
        pos = vec2_div(vec2_sub(pos, self->m_EditionZone.min), aabb_get_size(&self->m_EditionZone));
        pos = vec2_floor(vec2_add(vec2_scale(pos, self->m_GridSubdivision), vec2_splat(.5f)));
        pos = vec2_mul(vec2_scale(pos, 1.f / self->m_GridSubdivision), aabb_get_size(&self->m_EditionZone));
        pos = vec2_add(pos, self->m_EditionZone.min);
    }

    self->m_MouseLastPosition = self->m_MousePosition;
    self->m_MousePosition = pos;

    struct primitive* selected = primitive_editor_selected_primitive_valid(self) ? plist_get(self->m_SelectedPrimitiveIndex) : NULL;

    if (self->m_CurrentState == primitive_editor_changing_radius)
    {
        float delta = pos.x - self->m_StartingPoint.x;
        float scale = float_max(0.001f, (self->m_Roundness + delta) / self->m_Roundness);
        *selected = self->m_CopiedPrimitive;
        if (selected->shape == shape_oriented_ellipse)
            primitive_scale(selected, scale);
        else
        {
            vec2 center = selected->shape == shape_pie ? selected->points[0] : selected->center;
            for(uint32_t i=0; i<primitive_get_num_points(selected->shape); ++i)
            {
                vec2 to_point = vec2_sub(self->m_CopiedPrimitive.points[i], center);
                selected->points[i] = vec2_add(vec2_scale(to_point, scale), center);
            }
        }
        primitive_update_aabb(selected);
    }
    else if (self->m_CurrentState == primitive_editor_changing_dimension)
    {
        float delta = pos.x - self->m_StartingPoint.x;
        switch (selected->shape)
        {
        case shape_disc:
            selected->roundness = float_clamp(self->m_Roundness + delta, 0.f, 1000.f);
            break;
        case shape_oriented_ellipse:
        case shape_oriented_box:
            selected->width = float_clamp(self->m_Width + delta, 0.f, 1000.f);
            break;
        case shape_trapezoid:
            selected->width = float_clamp(self->m_Width + delta, 0.f, 400.f);
            break;
        case shape_pie:
            selected->aperture = float_clamp(self->m_Aperture + delta * 0.01f, 0.f, VEC2_PI);
            break;
        default:
            break;
        }
        primitive_update_aabb(selected);
    }
    else if (self->m_CurrentState == primitive_editor_changing_roundness)
    {
        selected->roundness = float_max(0.f, self->m_Roundness + pos.x - self->m_StartingPoint.x);
        primitive_update_aabb(selected);
    }
    else if (self->m_CurrentState == primitive_editor_set_roundness)
    {
        self->m_Roundness = vec2_distance(pos, self->m_Reference);
    }
    else if (self->m_CurrentState == primitive_editor_set_width)
    {
        self->m_Width = vec2_distance(pos, self->m_Reference) * 2.f;
    }
    else if (self->m_CurrentState == primitive_editor_set_second_width)
    {
        self->m_SecondWidth = vec2_distance(pos, self->m_Reference) * 2.f;
    }
    else if (self->m_CurrentState == primitive_editor_set_angle)
    {
        vec2 to_mouse = vec2_sub(self->m_MousePosition, self->m_PrimitivePoints[0]);
        vec2_normalize(&to_mouse);
        self->m_Aperture = acosf(vec2_dot(self->m_Direction, to_mouse));
    }
    else if (self->m_CurrentState == primitive_editor_moving_point && self->m_pGrabbedPoint != NULL)
    {
        *self->m_pGrabbedPoint = self->m_MousePosition;
        primitive_update_aabb(selected);
    }
    else if (self->m_CurrentState == primitive_editor_moving_primitive)
    {
        if (!vec2_similar(self->m_MousePosition, self->m_Reference, 0.1f))
        {
            if (self->m_MultipleSelectionCount > 1 && !self->m_DragMoved)
                primitive_editor_undo_snapshot(self);
            vec2 delta = vec2_sub(self->m_MousePosition, self->m_Reference);
            for (uint32_t i = 0; i < self->m_MultipleSelectionCount; ++i)
            {
                struct primitive* primitive = plist_get(self->m_MultipleSelection[i]);
                primitive_translate(primitive, delta);
                primitive_update_aabb(primitive);
            }
            self->m_Reference = self->m_MousePosition;
            self->m_DragMoved = true;
        }
    }
    else if (self->m_CurrentState == primitive_editor_marquee_selecting)
    {
        if (!vec2_similar(self->m_MousePosition, self->m_StartingPoint, 0.1f))
            self->m_DragMoved = true;
        primitive_editor_select_marquee(self);
    }
    else if (self->m_CurrentState == primitive_editor_rotating_primitive)
    {
        *selected = self->m_CopiedPrimitive;
        primitive_rotate(selected, vec2_atan2(vec2_sub(self->m_MousePosition, self->m_Reference)));
        primitive_update_aabb(selected);
    }
    else if (self->m_CurrentState == primitive_editor_scaling_primitive)
    {
        *selected = self->m_CopiedPrimitive;

        float scale = (self->m_MousePosition.x - self->m_Reference.x); ;
        if (scale>0.f)
            scale = (scale / (aabb_get_size(&self->m_EditionZone).x * 0.1f)) + 1.f;
        else
            scale = float_max(1.f + (scale / (aabb_get_size(&self->m_EditionZone).x * 0.1f)), 0.1f);

        primitive_scale(selected, scale);
        primitive_update_aabb(selected);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_duplicate_selected(struct primitive_editor* self)
{
    if (primitive_editor_selected_primitive_valid(self))
    {
        struct primitive new_primitive = *plist_get(self->m_SelectedPrimitiveIndex);
        primitive_assign_unique_name(&new_primitive);
        plist_push(&new_primitive);
        primitive_editor_set_selected_primitive(self, plist_last());
        log_debug("primitive duplicated");
    }
}

//----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_set_state(struct primitive_editor* self, enum primitive_editor_state new_state)
{
    if (self->m_CurrentState == primitive_editor_idle && new_state == primitive_editor_adding_points)
    {
        self->m_CurrentPoint = 0;
        mouse_cursor_set(mouse_cursor_crosshair);
    }

    if (new_state == primitive_editor_scaling_primitive)
    {
        self->m_CopiedPrimitive = *(plist_get(self->m_SelectedPrimitiveIndex));
        mouse_cursor_set(mouse_cursor_hresize);
    }

    if (new_state == primitive_editor_rotating_primitive)
    {
        self->m_CopiedPrimitive = *(plist_get(self->m_SelectedPrimitiveIndex));

        self->m_Angle = 0.f;
        mouse_cursor_set(mouse_cursor_crosshair);
    }

    if (new_state == primitive_editor_set_roundness)
    {
        self->m_Reference = self->m_MousePosition;
        self->m_Roundness = 0.f;
        mouse_cursor_set(mouse_cursor_hresize);
    }

    if (new_state == primitive_editor_set_width)
    {
        self->m_Width = 0.f;
        self->m_Reference = self->m_MousePosition;
        mouse_cursor_set(mouse_cursor_hresize);
    }

    if (new_state == primitive_editor_set_second_width)
    {
        self->m_SecondWidth = self->m_Width;
        self->m_Reference = self->m_PrimitivePoints[1];
        mouse_cursor_set(mouse_cursor_hresize);
    }

    if (new_state == primitive_editor_set_angle)
    {
        self->m_Aperture = 0.f;
        self->m_Reference = self->m_MousePosition;
        mouse_cursor_set(mouse_cursor_hresize);
    }

    if (self->m_CurrentState == primitive_editor_moving_point && new_state == primitive_editor_idle)
        self->m_pGrabbedPoint = NULL;

    if (new_state == primitive_editor_moving_point)
        mouse_cursor_set(mouse_cursor_hand);

    if (new_state == primitive_editor_marquee_selecting)
        mouse_cursor_set(mouse_cursor_crosshair);

    if (new_state == primitive_editor_moving_primitive)
        mouse_cursor_set(mouse_cursor_resize_all);

    if (new_state == primitive_editor_changing_roundness || new_state == primitive_editor_changing_dimension ||
        new_state == primitive_editor_changing_radius)
        mouse_cursor_set(mouse_cursor_hresize);

    if (new_state == primitive_editor_idle)
        mouse_cursor_default();

    self->m_CurrentState = new_state;
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_on_mouse_button(struct primitive_editor* self, int button, int action, uint32_t mods)
{
    bool left_button_pressed = (button == SAPP_MOUSEBUTTON_LEFT && action == 1);

    if (self->m_CurrentState == primitive_editor_idle && left_button_pressed && aabb_test_point(&self->m_EditionZone, self->m_MousePosition) &&
        (mods & SAPP_MODIFIER_CTRL))
    {
        uint32_t picked = primitive_editor_pick_primitive(self);
        primitive_editor_set_selected_primitive(self, picked);
        if (primitive_editor_selected_primitive_valid(self))
        {
            struct primitive* selected = plist_get(self->m_SelectedPrimitiveIndex);
            if (selected->shape == shape_disc || selected->shape == shape_oriented_ellipse || selected->shape == shape_oriented_box ||
                selected->shape == shape_trapezoid || selected->shape == shape_pie)
            {
                self->m_StartingPoint = self->m_MousePosition;
                self->m_Roundness = selected->roundness;
                self->m_Width = selected->width;
                self->m_Aperture = selected->aperture;
                primitive_editor_set_state(self, primitive_editor_changing_dimension);
            }
        }
    }
    else if (self->m_CurrentState == primitive_editor_idle && left_button_pressed && aabb_test_point(&self->m_EditionZone, self->m_MousePosition) &&
             (mods & SAPP_MODIFIER_SHIFT))
    {
        uint32_t picked = primitive_editor_pick_primitive(self);
        primitive_editor_set_selected_primitive(self, picked);
        if (primitive_editor_selected_primitive_valid(self))
        {
            struct primitive* selected = plist_get(self->m_SelectedPrimitiveIndex);
            if (selected->shape == shape_oriented_ellipse || selected->shape == shape_pie || selected->shape == shape_arc)
            {
                float radius = selected->radius;
                if (selected->shape == shape_oriented_ellipse)
                    radius = vec2_distance(selected->points[0], selected->points[1]) * .5f;
                if (radius > 0.f)
                {
                    self->m_Roundness = radius;
                    self->m_StartingPoint = self->m_MousePosition;
                    self->m_CopiedPrimitive = *selected;
                    primitive_editor_set_state(self, primitive_editor_changing_radius);
                }
            }
            else if (selected->shape == shape_disc || selected->shape == shape_triangle ||
                     selected->shape == shape_oriented_box || selected->shape == shape_trapezoid)
            {
                self->m_StartingPoint = self->m_MousePosition;
                self->m_Roundness = selected->roundness;
                primitive_editor_set_state(self, primitive_editor_changing_roundness);
            }
        }
    }
    else if (self->m_CurrentState == primitive_editor_idle && left_button_pressed && aabb_test_point(&self->m_EditionZone, self->m_MousePosition))
    {
        uint32_t picked = primitive_editor_pick_primitive(self);
        if (picked != INVALID_INDEX && (mods & SAPP_MODIFIER_SUPER))
        {
            primitive_editor_toggle_selection(self, picked);
            self->m_PressedPrimitiveIndex = INVALID_INDEX;
        }
        else if (picked == INVALID_INDEX && !(mods & SAPP_MODIFIER_SUPER))
        {
            primitive_editor_set_selected_primitive(self, INVALID_INDEX);
            self->m_PressedPrimitiveIndex = INVALID_INDEX;
            self->m_StartingPoint = self->m_MousePosition;
            self->m_Reference = self->m_MousePosition;
            self->m_DragMoved = false;
            primitive_editor_set_state(self, primitive_editor_marquee_selecting);
        }
        else if (picked != INVALID_INDEX)
        {
            if (!(mods & SAPP_MODIFIER_ALT) && primitive_editor_selected_primitive_valid(self) && self->m_SelectedPrimitiveIndex == picked)
            {
                struct primitive* primitive = plist_get(self->m_SelectedPrimitiveIndex);
                for (uint32_t i = 0; i < primitive_get_num_points(primitive->shape); ++i)
                {
                    if (point_in_disc(primitive_get_points(primitive, i), primitive_point_radius, self->m_MousePosition))
                    {
                        self->m_pGrabbedPoint = &primitive->points[i];
                        *self->m_pGrabbedPoint = self->m_MousePosition;
                        self->m_PressedPrimitiveIndex = INVALID_INDEX;
                        primitive_editor_set_state(self, primitive_editor_moving_point);
                        break;
                    }
                }
            }

            if (self->m_CurrentState == primitive_editor_idle)
            {
                if (mods & SAPP_MODIFIER_ALT)
                {
                    primitive_editor_set_selected_primitive(self, picked);
                    primitive_editor_duplicate_selected(self);
                    primitive_editor_undo_snapshot(self);
                    self->m_PressedPrimitiveIndex = self->m_SelectedPrimitiveIndex;
                }
                else
                {
                    if (!primitive_editor_is_index_selected(self, picked))
                        primitive_editor_set_selected_primitive(self, picked);
                    self->m_PressedPrimitiveIndex = picked;
                }
                self->m_Reference = self->m_MousePosition;
                self->m_StartingPoint = self->m_MousePosition;
                self->m_DragMoved = false;
                primitive_editor_set_state(self, primitive_editor_moving_primitive);
            }
        }
    }
    else if (self->m_CurrentState == primitive_editor_marquee_selecting && button == SAPP_MOUSEBUTTON_LEFT && action == 0)
    {
        if (self->m_DragMoved)
            primitive_editor_select_marquee(self);
        else
            primitive_editor_set_selected_primitive(self, INVALID_INDEX);
        primitive_editor_set_state(self, primitive_editor_idle);
    }
    else if (self->m_CurrentState == primitive_editor_moving_point && self->m_pGrabbedPoint != NULL)
    {
        if (button == SAPP_MOUSEBUTTON_LEFT && action == 0)
        {
            primitive_update_aabb(plist_get(self->m_SelectedPrimitiveIndex));
            primitive_editor_set_state(self, primitive_editor_idle);
            primitive_editor_undo_snapshot(self);
        }
    }
    else if (self->m_CurrentState == primitive_editor_moving_primitive && button == SAPP_MOUSEBUTTON_LEFT && action == 0)
    {
        if (self->m_DragMoved)
        {
            primitive_editor_undo_snapshot(self);
        }
        else if (self->m_MultipleSelectionCount > 1 && self->m_PressedPrimitiveIndex < plist_size())
        {
            primitive_editor_set_selected_primitive(self, self->m_PressedPrimitiveIndex);
        }
        self->m_PressedPrimitiveIndex = INVALID_INDEX;
        primitive_editor_set_state(self, primitive_editor_idle);
    }
    else if (self->m_CurrentState == primitive_editor_changing_roundness && button == SAPP_MOUSEBUTTON_LEFT && action == 0)
    {
        struct primitive* selected = plist_get(self->m_SelectedPrimitiveIndex);
        primitive_update_aabb(selected);
        primitive_editor_set_state(self, primitive_editor_idle);
        if (selected->roundness != self->m_Roundness)
            primitive_editor_undo_snapshot(self);
    }
    else if (self->m_CurrentState == primitive_editor_changing_dimension && button == SAPP_MOUSEBUTTON_LEFT && action == 0)
    {
        struct primitive* selected = plist_get(self->m_SelectedPrimitiveIndex);
        primitive_update_aabb(selected);
        primitive_editor_set_state(self, primitive_editor_idle);
        if (selected->roundness != self->m_Roundness || selected->width != self->m_Width ||
            selected->aperture != self->m_Aperture)
            primitive_editor_undo_snapshot(self);
    }
    else if (self->m_CurrentState == primitive_editor_changing_radius && button == SAPP_MOUSEBUTTON_LEFT && action == 0)
    {
        struct primitive* selected = plist_get(self->m_SelectedPrimitiveIndex);
        primitive_update_aabb(selected);
        primitive_editor_set_state(self, primitive_editor_idle);
        if (fabsf(self->m_MousePosition.x - self->m_StartingPoint.x) > 0.1f)
            primitive_editor_undo_snapshot(self);
    }
    else if (self->m_CurrentState == primitive_editor_adding_points && left_button_pressed)
    {
        if (!aabb_test_point(&self->m_EditionZone, self->m_MousePosition))
            primitive_editor_set_state(self, primitive_editor_idle);

        assert(self->m_CurrentPoint < PRIMITIVE_MAXPOINTS);
        self->m_PrimitivePoints[self->m_CurrentPoint++] = self->m_MousePosition;

        if (self->m_CurrentPoint == primitive_get_num_points(self->m_PrimitiveShape))
        {
            if (self->m_PrimitiveShape == shape_oriented_box || self->m_PrimitiveShape == shape_oriented_ellipse || self->m_PrimitiveShape == shape_trapezoid)
                primitive_editor_set_state(self, primitive_editor_set_width);
            else if (self->m_PrimitiveShape == shape_pie)
            {
                self->m_Direction = vec2_sub(self->m_PrimitivePoints[1], self->m_PrimitivePoints[0]);
                vec2_normalize(&self->m_Direction);
                primitive_editor_set_state(self, primitive_editor_set_angle);
            }
            else
                primitive_editor_set_state(self, primitive_editor_set_roundness);
        }
    }
    else if (self->m_CurrentState == primitive_editor_set_width && left_button_pressed)
    {
        if (self->m_PrimitiveShape == shape_oriented_box)
            primitive_editor_set_state(self, primitive_editor_set_roundness);
        else if (self->m_PrimitiveShape == shape_oriented_ellipse)
            primitive_editor_set_state(self, primitive_editor_create_primitive);
        else if (self->m_PrimitiveShape == shape_trapezoid)
            primitive_editor_set_state(self, primitive_editor_set_second_width);
    }
    else if (self->m_CurrentState == primitive_editor_set_second_width && left_button_pressed)
    {
        primitive_editor_set_state(self, primitive_editor_set_roundness);
    }
    else if (self->m_CurrentState == primitive_editor_set_roundness && left_button_pressed)
    {
        primitive_editor_set_state(self, primitive_editor_create_primitive);
    }
    else if (self->m_CurrentState == primitive_editor_set_angle && left_button_pressed)
    {
        primitive_editor_set_state(self, primitive_editor_create_primitive);
    }
    else if ((self->m_CurrentState == primitive_editor_rotating_primitive || self->m_CurrentState == primitive_editor_scaling_primitive) && left_button_pressed)
    {
        primitive_update_aabb(plist_get(self->m_SelectedPrimitiveIndex));
        primitive_editor_set_state(self, primitive_editor_idle);
        primitive_editor_undo_snapshot(self);
    }

    if (self->m_CurrentState == primitive_editor_create_primitive)
    {
        struct primitive new_primitive;
        primitive_init(&new_primitive, self->m_PrimitiveShape, unpacked_color(primitive_palette.entries[0]), self->m_Roundness, self->m_Width);

        if (self->m_PrimitiveShape == shape_arc || self->m_PrimitiveShape == shape_spline)
            new_primitive.thickness = self->m_Roundness * 2.f;

        for(uint32_t i=0; i<primitive_get_num_points(self->m_PrimitiveShape); ++i)
            primitive_set_points(&new_primitive, i, self->m_PrimitivePoints[i]);

        if (self->m_PrimitiveShape == shape_pie)
            new_primitive.aperture = self->m_Aperture;

        if (self->m_PrimitiveShape == shape_trapezoid)
            new_primitive.radius = self->m_SecondWidth;

        primitive_update_aabb(&new_primitive);
        primitive_assign_unique_name(&new_primitive);

        plist_push(&new_primitive);
        primitive_editor_set_state(self, primitive_editor_idle);
        primitive_editor_set_selected_primitive(self, plist_last());
        primitive_editor_undo_snapshot(self);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_draw_dashed_line(struct renderer* context, vec2 p0, vec2 p1, draw_color color)
{
    vec2 direction = vec2_sub(p1, p0);
    float length = vec2_normalize(&direction);
    if (length <= 0.f)
        return;

    for (float offset = 0.f; offset < length; offset += 12.f)
    {
        float end = float_min(offset + 8.f, length);
        renderer_draw_line(context, vec2_add(p0, vec2_scale(direction, offset)), vec2_add(p0, vec2_scale(direction, end)), 1.5f, color);
    }
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_draw_dashed_box(struct renderer* context, aabb box, draw_color color)
{
    vec2 p0 = box.min;
    vec2 p1 = vec2_set(box.max.x, box.min.y);
    vec2 p2 = box.max;
    vec2 p3 = vec2_set(box.min.x, box.max.y);
    primitive_editor_draw_dashed_line(context, p0, p1, color);
    primitive_editor_draw_dashed_line(context, p1, p2, color);
    primitive_editor_draw_dashed_line(context, p2, p3, color);
    primitive_editor_draw_dashed_line(context, p3, p0, color);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_draw_selection(struct primitive_editor* self, struct renderer* context)
{
    for (uint32_t i = 0; i < self->m_MultipleSelectionCount; ++i)
        primitive_draw_selected(plist_get(self->m_MultipleSelection[i]), context, self->m_SelectedPrimitiveColor);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_draw(struct primitive_editor* self, struct renderer* context)
{
    renderer_set_cliprect_relative(context, &self->m_EditionZone);

    renderer_begin_combination(context, self->m_SmoothBlend, self->m_GlobalOutline != 0);

    for(uint32_t i=0; i<plist_size(); ++i)
    {
        struct primitive* p = plist_get(i);
        primitive_draw(p, context, p->roundness, draw_color_from_float(p->color.red, p->color.green, p->color.blue, 1.f));
    }

    renderer_end_combination(context);

    if (self->m_CurrentState == primitive_editor_adding_points)
    {
        for(uint32_t i=0; i<self->m_CurrentPoint; ++i)
            renderer_draw_disc(context, self->m_PrimitivePoints[i], primitive_point_radius, -1.f, fill_solid, self->m_PointColor);

        if (self->m_CurrentPoint == 1)
            renderer_draw_orientedbox(context, self->m_PrimitivePoints[0], self->m_MousePosition, 0.f, 0.f, -1.f, fill_solid, self->m_SelectedPrimitiveColor);

        if (self->m_PrimitiveShape == shape_triangle)
        {
            if (self->m_CurrentPoint == 2 || (self->m_CurrentPoint == 3 && vec2_similar(self->m_PrimitivePoints[1], self->m_PrimitivePoints[2], 0.001f)))
                renderer_draw_triangle(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_MousePosition,
                                       0.f, 0.f, fill_solid, self->m_SelectedPrimitiveColor);
        }
        else if (self->m_PrimitiveShape == shape_arc)
        {
            if (self->m_CurrentPoint == 2 || (self->m_CurrentPoint == 3 && vec2_similar(self->m_PrimitivePoints[1], self->m_PrimitivePoints[2], 0.001f)))
                renderer_draw_arc_from_circle(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_MousePosition,
                                             0.f, fill_solid, self->m_SelectedPrimitiveColor);
        }
        else if (self->m_PrimitiveShape == shape_spline)
        {
            if (self->m_CurrentPoint == 2 || (self->m_CurrentPoint == 3 && vec2_similar(self->m_PrimitivePoints[1], self->m_PrimitivePoints[2], 0.001f)))
                primitive_draw_spline(context, (vec2[]) {self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_MousePosition}, 3, 0.f,
                                      self->m_SelectedPrimitiveColor);
            else if (self->m_CurrentPoint == 3 || (self->m_CurrentPoint == 4 && vec2_similar(self->m_PrimitivePoints[2], self->m_PrimitivePoints[3], 0.001f)))
                primitive_draw_spline(context, (vec2[]) {self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_PrimitivePoints[2],
                                                         self->m_MousePosition}, 4, 0.f, self->m_SelectedPrimitiveColor);
        }
        renderer_draw_disc(context, self->m_MousePosition, primitive_point_radius, -1.f, fill_solid, self->m_PointColor);
    }
    else if (self->m_CurrentState == primitive_editor_set_width)
    {
        renderer_draw_disc(context, self->m_Reference, primitive_point_radius, -1.f, fill_solid, self->m_PointColor);

        if (self->m_PrimitiveShape == shape_oriented_box)
            renderer_draw_orientedbox(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, 0.f, 0.f,
                                      fill_solid, self->m_SelectedPrimitiveColor);
        else if (self->m_PrimitiveShape == shape_oriented_ellipse)
            renderer_draw_ellipse(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, 0.f, fill_solid,
                                  self->m_SelectedPrimitiveColor);
        else if (self->m_PrimitiveShape == shape_trapezoid)
            renderer_draw_trapezoid(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, self->m_Width, 0.f, 0.f,
                                    fill_solid, self->m_SelectedPrimitiveColor);
    }
    else if (self->m_CurrentState == primitive_editor_set_second_width)
    {
        renderer_draw_trapezoid(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, self->m_SecondWidth, 0.f, 0.f,
                                fill_solid, self->m_SelectedPrimitiveColor);
    }
    else if (self->m_CurrentState == primitive_editor_set_roundness)
    {
        renderer_draw_disc(context, self->m_Reference, primitive_point_radius, -1.f, fill_solid, self->m_PointColor);

        if (self->m_PrimitiveShape == shape_triangle)
            renderer_draw_triangle(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_PrimitivePoints[2], self->m_Roundness, 0.f,
                                   fill_solid, self->m_SelectedPrimitiveColor);
        else if (self->m_PrimitiveShape == shape_disc)
            renderer_draw_disc(context, self->m_PrimitivePoints[0], self->m_Roundness, -1.f, fill_solid, self->m_SelectedPrimitiveColor);
        else if (self->m_PrimitiveShape == shape_oriented_box)
            renderer_draw_orientedbox(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, self->m_Roundness, 0.f,
                                      fill_solid, self->m_SelectedPrimitiveColor);
        else if (self->m_PrimitiveShape == shape_arc)
        {
            float thickness = float_min(self->m_Roundness * 2.f, primitive_max_thickness);
            renderer_draw_arc_from_circle(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_PrimitivePoints[2], thickness,
                                          fill_solid, self->m_SelectedPrimitiveColor);
        }
        else if (self->m_PrimitiveShape == shape_spline)
        {
            float thickness = float_min(self->m_Roundness * 2.f, primitive_max_thickness);
            primitive_draw_spline(context, self->m_PrimitivePoints, primitive_get_num_points(self->m_PrimitiveShape), thickness,
                                  self->m_SelectedPrimitiveColor);
        }
        else if (self->m_PrimitiveShape == shape_trapezoid)
            renderer_draw_trapezoid(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Width, self->m_SecondWidth, self->m_Roundness, 0.f,
                                    fill_solid, self->m_SelectedPrimitiveColor);
    }
    else if (self->m_CurrentState == primitive_editor_set_angle)
    {
        renderer_draw_pie(context, self->m_PrimitivePoints[0], self->m_PrimitivePoints[1], self->m_Aperture, 0.f, fill_solid, self->m_SelectedPrimitiveColor);
    }
    else if (self->m_CurrentState == primitive_editor_marquee_selecting)
    {
        primitive_editor_draw_selection(self, context);
        primitive_editor_draw_dashed_box(context, primitive_editor_marquee_box(self), self->m_SelectedPrimitiveColor);
    }
    else if (self->m_CurrentState == primitive_editor_idle)
    {
        mouse_cursor_default();
        for(uint32_t i=0; i<plist_size(); ++i)
        {
            struct primitive* primitive = plist_get(i);
            if (primitive_test_mouse_cursor(primitive, self->m_MousePosition, true))
            {
                primitive_draw_selected(primitive, context, self->m_HoveredPrimitiveColor);
                if (primitive_editor_is_index_selected(self, i))
                    mouse_cursor_set(mouse_cursor_hand);
            }
        }
        primitive_editor_draw_selection(self, context);
    }
    else if (self->m_CurrentState == primitive_editor_moving_point || self->m_CurrentState == primitive_editor_moving_primitive ||
             self->m_CurrentState == primitive_editor_changing_roundness || self->m_CurrentState == primitive_editor_changing_dimension ||
             self->m_CurrentState == primitive_editor_changing_radius)
    {
        primitive_editor_draw_selection(self, context);
    }
    else if (self->m_CurrentState == primitive_editor_rotating_primitive || self->m_CurrentState == primitive_editor_scaling_primitive)
    {
        primitive_editor_draw_selection(self, context);
    }

    if (self->m_AABBDebug)
    {
        for(uint32_t i=0; i<plist_size(); ++i)
        {
            struct primitive* p = plist_get(i);
            primitive_draw_aabb(p, context, 0x3fe01010u);
        }
    }

    renderer_pop_clip(context);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_serialize(struct primitive_editor* self, serializer_context* context, bool normalization)
{
    serializer_write_float(context, self->m_SmoothBlend);
    serializer_write_uint32_t(context, self->m_SelectedPrimitiveIndex);
    plist_serialize(context, normalization, &self->m_EditionZone);
    palette_serialize(context, &primitive_palette);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_deserialize(struct primitive_editor* self, serializer_context* context, uint16_t major, uint16_t minor, bool normalization)
{
    uint32_t selected_index;
    bool discarded;
    if (minor < 9)
        serializer_read_float(context);
    self->m_SmoothBlend = serializer_read_float(context);
    selected_index = serializer_read_uint32_t(context);

    if (minor==5)
        serializer_read_float(context);

    discarded = plist_deserialize_filtered(context, major, minor, normalization, &self->m_EditionZone);
    if (!discarded && selected_index < plist_size())
        primitive_editor_set_selected_primitive(self, selected_index);
    else
        primitive_editor_set_selected_primitive(self, INVALID_INDEX);

    if (minor >= 7)
        palette_deserialize(context, &primitive_palette);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_serialize_undo(struct primitive_editor* self, serializer_context* context)
{
    primitive_editor_serialize(self, context, false);
    serializer_write_uint32_t(context, self->m_MultipleSelectionCount);
    for (uint32_t i = 0; i < self->m_MultipleSelectionCount; ++i)
        serializer_write_uint32_t(context, self->m_MultipleSelection[i]);
}

//-----------------------------------------------------------------------------------------------------------------------------
static void primitive_editor_deserialize_undo(struct primitive_editor* self, serializer_context* context, uint16_t major, uint16_t minor)
{
    primitive_editor_deserialize(self, context, major, minor, false);
    uint32_t count = serializer_read_uint32_t(context);
    if (count > plist_size() || count > PRIMITIVE_LIST_CAPACITY)
    {
        primitive_editor_set_selected_primitive(self, INVALID_INDEX);
        return;
    }

    bool valid = true;
    for (uint32_t i = 0; i < count; ++i)
    {
        uint32_t index = serializer_read_uint32_t(context);
        if (index >= plist_size())
        {
            valid = false;
            break;
        }
        self->m_MultipleSelection[i] = index;
    }
    if (!valid)
    {
        primitive_editor_set_selected_primitive(self, INVALID_INDEX);
        return;
    }
    self->m_MultipleSelectionCount = count;
    primitive_editor_sync_primary(self);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_undo_snapshot(struct primitive_editor* self)
{
    serializer_context serializer;
    size_t max_size;

    void* buffer = undo_begin_snapshot(self->m_pUndoContext, &max_size);
    serializer_init(&serializer, buffer, max_size);
    primitive_editor_serialize_undo(self, &serializer);

    if (serializer_get_status(&serializer) == serializer_write_error)
    {
        log_debug("undo buffer is full, increasing size");
        undo_increase_buffer(self->m_pUndoContext);
        primitive_editor_undo_snapshot(self);
    }
    else
    {
        undo_end_snapshot(self->m_pUndoContext, buffer, serializer_get_position(&serializer));
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_undo(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_adding_points || self->m_CurrentState == primitive_editor_set_roundness)
        primitive_editor_set_state(self, primitive_editor_idle);
    else if (self->m_CurrentState == primitive_editor_idle)
    {
        serializer_context serializer;
        size_t max_size;
        void* pBuffer = undo_undo(self->m_pUndoContext, &max_size);

        if (pBuffer != NULL)
        {
            serializer_init(&serializer, pBuffer, max_size);
            primitive_editor_deserialize_undo(self, &serializer, TDS_MAJOR, TDS_MINOR);
            if (serializer_get_status(&serializer) == serializer_read_error)
                log_fatal("corrupted undo buffer");
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_copy(struct primitive_editor* self)
{
    if (primitive_editor_selected_primitive_valid(self))
    {
        self->m_CopiedPrimitive = *plist_get(self->m_SelectedPrimitiveIndex);
        log_debug("primitive copied");
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_paste(struct primitive_editor* self)
{
    if (primitive_is_valid(&self->m_CopiedPrimitive))
    {
        vec2 center = primitive_compute_center(&self->m_CopiedPrimitive);
        primitive_translate(&self->m_CopiedPrimitive, vec2_sub(self->m_MousePosition, center));
        primitive_update_aabb(&self->m_CopiedPrimitive);
        primitive_assign_unique_name(&self->m_CopiedPrimitive);
        plist_push(&self->m_CopiedPrimitive);
        primitive_editor_set_selected_primitive(self, plist_last());
        primitive_editor_undo_snapshot(self);
        log_debug("primitive pasted");
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_delete(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_idle && primitive_editor_selected_primitive_valid(self))
    {
        plist_erase(self->m_SelectedPrimitiveIndex);
        primitive_editor_set_selected_primitive(self, INVALID_INDEX);
        log_debug("primitive deleted");
        primitive_editor_undo_snapshot(self);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_export(struct primitive_editor* self)
{
    plist_export(self->m_SmoothBlend, &self->m_EditionZone);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_start_new_shape(struct primitive_editor* self, enum primitive_shape shape)
{
    if (self->m_CurrentState == primitive_editor_idle)
    {
        self->m_PrimitiveShape = shape;
        primitive_editor_set_state(self, primitive_editor_adding_points);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_start_scale(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_idle && primitive_editor_selected_primitive_valid(self))
    {
        self->m_Reference = plist_get(self->m_SelectedPrimitiveIndex)->aabb.max;
        primitive_editor_set_state(self, primitive_editor_scaling_primitive);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_start_rotate(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_idle && primitive_editor_selected_primitive_valid(self))
    {
        primitive_editor_set_state(self, primitive_editor_rotating_primitive);
        self->m_Reference = primitive_compute_center(&self->m_CopiedPrimitive);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_move_layer_up(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_idle && primitive_editor_selected_primitive_valid(self))
    {
        struct primitive temp = *plist_get(self->m_SelectedPrimitiveIndex);
        plist_erase(self->m_SelectedPrimitiveIndex);
        plist_push(&temp);
        primitive_editor_set_selected_primitive(self, plist_last());
        primitive_editor_undo_snapshot(self);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_move_layer_down(struct primitive_editor* self)
{
    if (self->m_CurrentState == primitive_editor_idle && primitive_editor_selected_primitive_valid(self))
    {
        struct primitive temp = *plist_get(self->m_SelectedPrimitiveIndex);
        plist_erase(self->m_SelectedPrimitiveIndex);
        plist_insert(0, &temp);
        primitive_editor_set_selected_primitive(self, 0);
        primitive_editor_undo_snapshot(self);
    }
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_commit_selected(struct primitive_editor* self)
{
    primitive_editor_refresh_selected_aabb(self);
    primitive_editor_undo_snapshot(self);
}

//----------------------------------------------------------------------------------------------------------------------------
void primitive_editor_terminate(struct primitive_editor* self)
{
    palette_free(&primitive_palette);
    plist_terminate();
    UNUSED_VARIABLE(self);
}
