cmake_minimum_required(VERSION 3.25)

if(CMAKE_GENERATOR STREQUAL "Xcode")
    set(CMAKE_MACOSX_BUNDLE TRUE)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 11)
set(CMAKE_DEBUG_FLAGS "-g -O0")
set(CMAKE_RELEASE_FLAGS "-O3 -DNDEBUG -Wall -Wextra -Wno-missing-braces")

project(ToodeeSculpt)

# --- Build the binarize ---
add_executable(binarize
./src/tools/binarize.c
./src/system/bin2h.c
./src/system/format.c
./src/renderer/shader_reader.c
)

# --- Prebuild step ---
add_custom_command(
        OUTPUT bin_output.txt
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMAND binarize > bin_output.txt
        DEPENDS binarize
)

# --- Build ToodeeSculpt ---

add_executable(ToodeeSculpt
./src/app.c
./src/headless/headless.c
./src/headless/script.c
./src/icons.c
./src/main.c
./src/sokol_app.mm
./src/mouse_cursors.c
./src/editor/editor.c
./src/editor/export.c
./src/editor/primitive.c
./src/editor/primitive_list.c
./src/editor/primitive_editor.c
./src/renderer/Renderer.c
./src/ui/ui.c
./src/ui/ui_draw.c
./src/ui/ui_chrome.c
./src/system/arc.c
./src/system/biarc.c
./src/system/color.c
./src/system/format.c
./src/system/log.c
./src/system/point_in.c
./src/system/psmooth.c
./src/system/palettes.c
./src/system/file_buffer.c
./src/system/sokol_time.c
./src/system/undo.c
./src/system/whereami.c
./src/system/vmem.c
./third_party/onedraw/onedraw.cpp
)

add_executable(unit_tests
./tests/unit_tests.c
./tests/test_color.c
./tests/test_ui.c
./tests/test_primitive.c
./tests/test_vec2.c
./tests/test_aabb.c
./tests/test_point_in.c
./tests/test_arc.c
./tests/test_biarc.c
./tests/test_psmooth.c
./tests/test_color_math.c
./tests/test_palettes.c
./tests/test_hash.c
./tests/test_format.c
./tests/test_serializer.c
./tests/test_undo.c
./tests/test_file_buffer.c
./tests/test_primitive_ops.c
./tests/test_export.c
./tests/test_editor.c
./tests/test_script.c
./tests/test_stubs.c
./src/headless/script.c
./src/editor/editor.c
./src/editor/primitive_editor.c
./src/editor/primitive.c
./src/editor/primitive_list.c
./src/editor/export.c
./src/ui/ui.c
./src/system/arc.c
./src/system/biarc.c
./src/system/color.c
./src/system/psmooth.c
./src/system/palettes.c
./src/system/hash.c
./src/system/format.c
./src/system/point_in.c
./src/system/undo.c
./src/system/file_buffer.c
./src/system/vmem.c
./src/system/log.c
)

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests)

option(TOODEE_COVERAGE "Build unit_tests with clang coverage instrumentation" OFF)
if(TOODEE_COVERAGE)
    target_compile_options(unit_tests PRIVATE -fprofile-instr-generate -fcoverage-mapping)
    target_link_options(unit_tests PRIVATE -fprofile-instr-generate)
endif()

option(TOODEE_SANITIZE "Build unit_tests with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(TOODEE_SANITIZE)
    target_compile_options(unit_tests PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all)
    target_link_options(unit_tests PRIVATE -fsanitize=address,undefined)
endif()

add_executable(screenshot_tests
./tests/screenshot_tests.c
./src/system/file_buffer.c
./src/system/log.c
)
target_compile_definitions(screenshot_tests PRIVATE
    TOODEE_BUILD_DIR="${CMAKE_BINARY_DIR}"
)
add_test(NAME screenshot_tests COMMAND screenshot_tests)
set_tests_properties(screenshot_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} LABELS "gpu")

add_custom_target(prebuild_step DEPENDS bin_output.txt)
add_dependencies(ToodeeSculpt prebuild_step)

target_link_libraries(ToodeeSculpt
        "-framework Metal"
        "-framework MetalKit"
        "-framework AppKit"
        "-framework Foundation"
        "-framework QuartzCore"
        ${CMAKE_SOURCE_DIR}/lib/libnfd.a
        )

target_compile_options(ToodeeSculpt PRIVATE
        $<$<CONFIG:Debug>:-g -O0 -Wall -Wextra -Wno-missing-braces>
        $<$<CONFIG:Release>:-O3 -DNDEBUG -Wall -Wextra -Wno-missing-braces>
)
