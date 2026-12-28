#include "../third_party/greatest.h"

SUITE_EXTERN(color_suite);
SUITE_EXTERN(ui_suite);
SUITE_EXTERN(primitive_suite);
SUITE_EXTERN(plist_suite);
SUITE_EXTERN(vec2_suite);
SUITE_EXTERN(aabb_suite);
SUITE_EXTERN(point_in_suite);
SUITE_EXTERN(arc_suite);
SUITE_EXTERN(biarc_suite);
SUITE_EXTERN(psmooth_suite);
SUITE_EXTERN(color_math_suite);
SUITE_EXTERN(palettes_suite);
SUITE_EXTERN(hash_suite);
SUITE_EXTERN(format_suite);
SUITE_EXTERN(serializer_suite);
SUITE_EXTERN(undo_suite);
SUITE_EXTERN(file_buffer_suite);
SUITE_EXTERN(primitive_ops_suite);
SUITE_EXTERN(export_suite);
SUITE_EXTERN(editor_suite);
SUITE_EXTERN(script_suite);

GREATEST_MAIN_DEFS();

int main(int argc, char **argv)
{
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(color_suite);
    RUN_SUITE(primitive_suite);
    RUN_SUITE(plist_suite);
    RUN_SUITE(ui_suite);
    RUN_SUITE(vec2_suite);
    RUN_SUITE(aabb_suite);
    RUN_SUITE(point_in_suite);
    RUN_SUITE(arc_suite);
    RUN_SUITE(biarc_suite);
    RUN_SUITE(psmooth_suite);
    RUN_SUITE(color_math_suite);
    RUN_SUITE(palettes_suite);
    RUN_SUITE(hash_suite);
    RUN_SUITE(format_suite);
    RUN_SUITE(serializer_suite);
    RUN_SUITE(undo_suite);
    RUN_SUITE(file_buffer_suite);
    RUN_SUITE(primitive_ops_suite);
    RUN_SUITE(export_suite);
    RUN_SUITE(editor_suite);
    RUN_SUITE(script_suite);
    GREATEST_MAIN_END();
}
