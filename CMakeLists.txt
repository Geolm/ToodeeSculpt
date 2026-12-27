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
./src/App.cpp
./src/Icons.c
./src/main.cpp
./src/sokol_app.mm
./src/MouseCursors.cpp
./src/editor/Editor.cpp
./src/editor/export.c
./src/editor/primitive.c
./src/editor/primitive_list.c
./src/editor/PrimitiveEditor.cpp
./src/renderer/Renderer.cpp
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
./src/system/sokol_time.c
./src/system/undo.c
./src/system/whereami.c
./src/system/vmem.c
./third_party/onedraw/onedraw.cpp
)

add_executable(unit_tests
./tests/unit_tests.c
./tests/test_stubs.c
./src/editor/primitive.c
./src/editor/primitive_list.c
./src/editor/export.c
./src/ui/ui.c
./src/system/arc.c
./src/system/biarc.c
./src/system/format.c
./src/system/point_in.c
./src/system/vmem.c
./src/system/log.c
)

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
