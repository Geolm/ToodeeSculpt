# Testing

## Unit tests

```sh
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/unit_tests          # or: (cd build && ctest --output-on-failure)
```

Suites live in `tests/test_*.c` (one file per module, registered in `tests/unit_tests.c`).
GPU-dependent code (`Renderer.c`, `app.c`, `onedraw`, `clay`) is not linked into `unit_tests`;
the renderer and cursor functions it touches are stubbed in `tests/test_stubs.c`.

## Coverage

```sh
cmake -B build-coverage -S . -DCMAKE_BUILD_TYPE=Release -DTOODEE_COVERAGE=ON
cmake --build build-coverage
./build-coverage/unit_tests
xcrun llvm-cov report ./build-coverage/unit_tests -instr-profile=build-coverage/default.profdata
```

`TOODEE_COVERAGE` instruments only `unit_tests`. Targets (in-scope lines):
pure logic (`vec2.h`, `aabb.h`, `point_in.c`, `arc.c`, `biarc.c`, `psmooth.c`,
`color.c`, `hash.c`, `format.c`, `serializer.h`) >= 90%;
`primitive.c`, `primitive_list.c`, `export.c`, `palettes.c`, `undo.c`,
`file_buffer.c` >= 85%; `primitive_editor.c` >= 70%; `ui.c` >= 60%.

## Sanitizers

```sh
cmake -B build-asan -S . -DCMAKE_BUILD_TYPE=Debug -DTOODEE_SANITIZE=ON
cmake --build build-asan
./build-asan/unit_tests
```

`TOODEE_SANITIZE` enables `-fsanitize=address,undefined` for `unit_tests`.

## Headless mode

```sh
./build/ToodeeSculpt -headless -script tests/scripts/disc.json -screenshot build/out.png
./build/ToodeeSculpt -headless -help
```

`-headless` runs the editor without a window: `app_init` uses an offscreen
Metal target (`device == NULL`), each script step is followed by one rendered
frame with a fixed 1/60 delta, and the process exits. Options: `-script`
(required), `-screenshot` (written after the last step if the script captures
nothing), `-width`/`-height` (default 1280x720).

Script files are JSON: `{"version": 1, "steps": [...]}`. Coordinates are in
canvas units (1920x1080). Step types: `mouse_move`, `mouse_down`, `mouse_up`,
`mouse_scroll`, `key_down`, `key_up`, `char`, `frame`, `screenshot`,
`start_shape`, `select_index`, `set_smooth_blend`, `set_show_grid`,
`set_snap_to_grid`, `undo`, `delete`, `copy`, `paste`, `new`, `start_scale`,
`start_rotate`, `move_layer_up`, `move_layer_down`, `commit_scene`.
`set_show_grid` and `set_snap_to_grid` take `"value": 1` or `0`.
Examples are in `tests/scripts/`. Run with `METAL_VALIDATION_ENABLED=1` when
changing renderer or headless code.

## Screenshot (PSNR) tests

```sh
./build/screenshot_tests                    # compares against tests/golden/*.png
./build/screenshot_tests --update-golden    # regenerate goldens from tests/scripts/
```

Cases are listed in `tests/golden/manifest.json` with a `min_psnr` threshold
(35 dB initially). The test runs the headless binary on each script, loads both
PNGs with `stb_image`, and asserts the PSNR over RGB channels. Regenerate
goldens only for intentional rendering changes, then review the binary diffs.
