#ifndef __MOUSE_CURSORS_H__
#define __MOUSE_CURSORS_H__

enum mouse_cursor_type
{
    mouse_cursor_arrow,
    mouse_cursor_ibeam,
    mouse_cursor_crosshair,
    mouse_cursor_hand,
    mouse_cursor_hresize,
    mouse_cursor_vresize,
    mouse_cursor_resize_all,
    mouse_cursor_count
};

#ifdef __cplusplus
extern "C" {
#endif

void mouse_cursor_set(enum mouse_cursor_type cursor);
void mouse_cursor_default(void);

#ifdef __cplusplus
}
#endif

#endif
