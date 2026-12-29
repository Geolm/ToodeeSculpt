#ifndef __PRIMITIVE_EDITOR_H__
#define __PRIMITIVE_EDITOR_H__

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include "../system/aabb.h"
#include "../system/serializer.h"
#include "../system/log.h"
#include "../renderer/renderer.h"
#include "primitive.h"
#include "primitive_list.h"

struct undo_context;

enum primitive_editor_state
{
    primitive_editor_idle,
    primitive_editor_adding_points,
    primitive_editor_set_width,
    primitive_editor_set_second_width,
    primitive_editor_set_roundness,
    primitive_editor_set_angle,
    primitive_editor_create_primitive,
    primitive_editor_moving_point,
    primitive_editor_moving_primitive,
    primitive_editor_rotating_primitive,
    primitive_editor_scaling_primitive,
    primitive_editor_changing_roundness,
    primitive_editor_changing_dimension,
    primitive_editor_changing_radius,
    primitive_editor_marquee_selecting
};

struct primitive_editor
{
    float m_SmoothBlend;
    uint32_t m_SelectedPrimitiveIndex;

    aabb m_EditionZone;
    vec2 m_MousePosition;
    vec2 m_MouseLastPosition;
    bool m_AABBDebug;
    bool m_SnapToGrid;
    float m_GridSubdivision;
    int m_GlobalOutline;

    draw_color m_PointColor;
    draw_color m_SelectedPrimitiveColor;
    draw_color m_HoveredPrimitiveColor;

    enum primitive_editor_state m_CurrentState;
    uint32_t m_CurrentPoint;
    vec2 m_PrimitivePoints[PRIMITIVE_MAXPOINTS];
    vec2 m_Reference;
    vec2 m_StartingPoint;
    vec2 m_Direction;
    float m_Width;
    float m_SecondWidth;
    float m_Roundness;
    float m_Aperture;
    float m_Angle;
    enum primitive_shape m_PrimitiveShape;

    uint32_t m_MultipleSelection[PRIMITIVE_LIST_CAPACITY];
    uint32_t m_MultipleSelectionCount;
    uint32_t m_PressedPrimitiveIndex;
    bool m_DragMoved;

    struct undo_context* m_pUndoContext;
    vec2* m_pGrabbedPoint;
    struct primitive m_CopiedPrimitive;
};


void primitive_editor_init(struct primitive_editor* self, aabb zone, struct undo_context* undo);
void primitive_editor_terminate(struct primitive_editor* self);
void primitive_editor_new(struct primitive_editor* self);
void primitive_editor_on_key_event(struct primitive_editor* self, int key, int action, uint32_t mods);
void primitive_editor_on_mouse_move(struct primitive_editor* self, vec2 pos);
void primitive_editor_on_mouse_button(struct primitive_editor* self, int button, int action, uint32_t mods);
void primitive_editor_draw(struct primitive_editor* self, struct renderer* context);
void primitive_editor_copy(struct primitive_editor* self);
void primitive_editor_paste(struct primitive_editor* self);
void primitive_editor_undo(struct primitive_editor* self);
void primitive_editor_delete(struct primitive_editor* self);
void primitive_editor_undo_snapshot(struct primitive_editor* self);
void primitive_editor_serialize(struct primitive_editor* self, serializer_context* context, bool normalization);
void primitive_editor_deserialize(struct primitive_editor* self, serializer_context* context, uint16_t major, uint16_t minor, bool normalization);
void primitive_editor_export(struct primitive_editor* self);
void primitive_editor_start_new_shape(struct primitive_editor* self, enum primitive_shape shape);
void primitive_editor_start_scale(struct primitive_editor* self);
void primitive_editor_start_rotate(struct primitive_editor* self);
void primitive_editor_move_layer_up(struct primitive_editor* self);
void primitive_editor_move_layer_down(struct primitive_editor* self);
void primitive_editor_commit_selected(struct primitive_editor* self);


static inline bool primitive_editor_selected_primitive_valid(struct primitive_editor const* self)
{
    return self->m_MultipleSelectionCount == 1 && self->m_SelectedPrimitiveIndex < plist_size();
}

static inline bool primitive_editor_set_selected_primitive(struct primitive_editor* self, uint32_t index)
{
    assert(index == INVALID_INDEX || index < plist_size());
    bool different = (self->m_SelectedPrimitiveIndex != index);
    self->m_SelectedPrimitiveIndex = index;
    self->m_MultipleSelectionCount = index == INVALID_INDEX ? 0 : 1;
    if (index != INVALID_INDEX)
        self->m_MultipleSelection[0] = index;
    return different;
}

static inline bool primitive_editor_is_idle(struct primitive_editor const* self)
{
    return self->m_CurrentState == primitive_editor_idle;
}

static inline bool primitive_editor_has_selection(struct primitive_editor const* self)
{
    return self->m_MultipleSelectionCount > 0;
}

//-----------------------------------------------------------------------------------------------------------------------------
static inline uint32_t primitive_editor_get_selection_count(struct primitive_editor const* self)
{
    return self->m_MultipleSelectionCount;
}

//-----------------------------------------------------------------------------------------------------------------------------
static inline bool primitive_editor_is_index_selected(struct primitive_editor const* self, uint32_t index)
{
    if (index >= plist_size())
        return false;
    for (uint32_t i = 0; i < self->m_MultipleSelectionCount; ++i)
    {
        if (self->m_MultipleSelection[i] == index)
            return true;
    }
    return false;
}

static inline uint32_t primitive_editor_get_primitive_count(void)
{
    return plist_size();
}

static inline uint32_t primitive_editor_get_selected_index(struct primitive_editor const* self)
{
    return primitive_editor_selected_primitive_valid(self) ? self->m_SelectedPrimitiveIndex : INVALID_INDEX;
}

static inline void primitive_editor_select_index(struct primitive_editor* self, uint32_t index)
{
    primitive_editor_set_selected_primitive(self, index);
}

static inline struct primitive* primitive_editor_get_selected_primitive(struct primitive_editor* self)
{
    return primitive_editor_selected_primitive_valid(self) ? plist_get(self->m_SelectedPrimitiveIndex) : NULL;
}

static inline void primitive_editor_refresh_selected_aabb(struct primitive_editor* self)
{
    if (primitive_editor_selected_primitive_valid(self))
        primitive_update_aabb(plist_get(self->m_SelectedPrimitiveIndex));
}

static inline bool primitive_editor_get_snap_to_grid(struct primitive_editor const* self)
{
    return self->m_SnapToGrid;
}

static inline void primitive_editor_set_snap_to_grid(struct primitive_editor* self, bool b)
{
    self->m_SnapToGrid = b;
}

static inline float primitive_editor_get_grid_subdivision(struct primitive_editor const* self)
{
    return self->m_GridSubdivision;
}

static inline void primitive_editor_set_grid_subdivision(struct primitive_editor* self, float f)
{
    self->m_GridSubdivision = f;
}

static inline bool primitive_editor_get_aabb_debug(struct primitive_editor const* self)
{
    return self->m_AABBDebug;
}

static inline void primitive_editor_set_aabb_debug(struct primitive_editor* self, bool flag)
{
    self->m_AABBDebug = flag;
}

static inline float primitive_editor_get_smooth_blend(struct primitive_editor const* self)
{
    return self->m_SmoothBlend;
}

static inline void primitive_editor_set_smooth_blend(struct primitive_editor* self, float value)
{
    self->m_SmoothBlend = value;
}

static inline bool primitive_editor_get_global_outline(struct primitive_editor const* self)
{
    return self->m_GlobalOutline != 0;
}

static inline void primitive_editor_set_global_outline(struct primitive_editor* self, bool enabled)
{
    self->m_GlobalOutline = enabled ? 1 : 0;
}

#endif
