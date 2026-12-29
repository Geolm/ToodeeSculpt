#include "primitive_list.h"
#include "primitive.h"
#include "export.h"
#include <assert.h>
#include <string.h>

#include "../../third_party/sokol_app.h"

#include "../system/log.h"
#include "../system/format.h"

static_assert(sizeof(struct primitive) * PRIMITIVE_LIST_CAPACITY <= 256 * 1024, "primitive list storage exceeds the 256 KiB static buffer limit");

const size_t clipboard_buffer_size = (1 << 20);

static struct primitive list_storage[PRIMITIVE_LIST_CAPACITY];
static uint32_t list_size;

// ---------------------------------------------------------------------------------------------------------------------------
void plist_init(uint32_t reservation)
{
    if (reservation > PRIMITIVE_LIST_CAPACITY)
        log_error("plist reservation %u exceeds capacity %u, using capacity", reservation, PRIMITIVE_LIST_CAPACITY);
    list_size = 0;
}

// ---------------------------------------------------------------------------------------------------------------------------
struct primitive* plist_get(uint32_t index)
{
    assert(index < list_size);
    return &list_storage[index];
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_clear(void)
{
    list_size = 0;
}

// ---------------------------------------------------------------------------------------------------------------------------
uint32_t plist_last(void)
{
    return plist_size() - 1;
}

// ---------------------------------------------------------------------------------------------------------------------------
uint32_t plist_size(void)
{
    return list_size;
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_push(struct primitive* p)
{
    if (list_size >= PRIMITIVE_LIST_CAPACITY)
    {
        log_error("primitive list is full, dropping primitive");
        return;
    }
    list_storage[list_size++] = *p;
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_erase(uint32_t index)
{
    assert(index < list_size);
    memmove(&list_storage[index], &list_storage[index + 1], (list_size - index - 1) * sizeof(struct primitive));
    list_size--;
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_insert(uint32_t index, struct primitive* p)
{
    assert(index <= list_size);
    if (list_size >= PRIMITIVE_LIST_CAPACITY)
    {
        log_error("primitive list is full, dropping primitive");
        return;
    }
    memmove(&list_storage[index + 1], &list_storage[index], (list_size - index) * sizeof(struct primitive));
    list_storage[index] = *p;
    list_size++;
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_resize(uint32_t new_size)
{
    if (new_size > PRIMITIVE_LIST_CAPACITY)
    {
        log_error("primitive list resize %u exceeds capacity %u, clamping", new_size, PRIMITIVE_LIST_CAPACITY);
        new_size = PRIMITIVE_LIST_CAPACITY;
    }
    list_size = new_size;
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_serialize(serializer_context* context, bool normalization, const aabb* edition_zone)
{
    size_t array_size = plist_size();
    serializer_write_size_t(context, array_size);
    for(uint32_t i=0; i<array_size; ++i)
    {
        struct primitive p = *plist_get(i);
        if (normalization)
            primitive_normalize(&p, edition_zone);

        primitive_serialize(&p, context);
    }
}

// ----------------------------------------------------------------------------------------------------------------------------
static bool plist_shape_supported(enum primitive_shape shape, uint16_t minor)
{
    // Legacy capsules and three-point curves are not supported by the current editor.
    if (shape == shape_uneven_capsule || (shape == shape_spline && minor < 3))
        return false;
    return primitive_get_num_points(shape) > 0;
}

// ----------------------------------------------------------------------------------------------------------------------------
bool plist_deserialize_filtered(serializer_context* context, uint16_t major, uint16_t minor, bool normalization, const aabb* edition_zone)
{
    size_t array_size = serializer_read_size_t(context);
    log_debug("%d primitives found", array_size);

    bool discarded = false;
    plist_clear();
    for (size_t i = 0; i < array_size; ++i)
    {
        struct primitive scratch;
        memset(&scratch, 0, sizeof(scratch));
        primitive_deserialize(&scratch, context, major, minor);
        if (!plist_shape_supported(scratch.shape, minor))
        {
            discarded = true;
            continue;
        }
        if (normalization)
            primitive_expand(&scratch, edition_zone);
        primitive_update_aabb(&scratch);
        if (plist_size() < PRIMITIVE_LIST_CAPACITY)
            plist_push(&scratch);
        else
            discarded = true;
    }
    for (uint32_t i = 0; i < plist_size(); ++i)
    {
        struct primitive* p = plist_get(i);
        if (p->name_length == 0)
            primitive_assign_unique_name(p);
    }
    return discarded;
}

// ----------------------------------------------------------------------------------------------------------------------------
void plist_deserialize(serializer_context* context, uint16_t major, uint16_t minor, bool normalization, const aabb* edition_zone)
{
    (void)plist_deserialize_filtered(context, major, minor, normalization, edition_zone);
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_export(float smooth_blend, const aabb* edition_zone)
{
    struct string_buffer clipboard = string_buffer_init(clipboard_buffer_size);

    shadertoy_start(&clipboard);

    float normalized_smooth_blend = smooth_blend / aabb_get_size(edition_zone).x;
    for(uint32_t i=0; i<plist_size(); ++i)
    {
        struct primitive p = *plist_get(i);
        primitive_normalize(&p, edition_zone);
        shadertoy_export_primitive(&clipboard, &p, i, normalized_smooth_blend);
    }

    shadertoy_finalize(&clipboard);
    sapp_set_clipboard_string(clipboard.buffer);

    string_buffer_terminate(&clipboard);
}

// ---------------------------------------------------------------------------------------------------------------------------
void plist_terminate(void)
{
    list_size = 0;
}
