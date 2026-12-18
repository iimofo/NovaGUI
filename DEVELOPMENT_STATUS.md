# NovaGUI 2.0 development status

## Resume here

The local 2.0.0-beta.1 work started at `c6f4e3c`. Read [PHASE7.md](PHASE7.md) for validation and [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) for remaining gates. No external distribution is authorized. Local fixes are in `2460f02`, SDK installation in `a339716`, the FreeType update in `8d41abd` and initial CI and documentation tooling in `6dd5e8a`.

## Historical freeze

NovaGUI 2.0 is feature-frozen on `development/v2`. The [Phase 6 record](PHASE6.md) covers the Windows 11 Pro LLVM-MinGW validation, 12/12 tests in each of Debug and Release, and demo and showcase smoke checks. MCP remains experimental and off by default. Keep changes local unless publication is authorized. Follow [AGENTS.md](AGENTS.md). Earlier phase records below are historical.

| Checkpoint | Scope |
| --- | --- |
| `7982d6d` | Original TinyGUI demo baseline |
| `4c6c532` | Foundation and modern typography |
| `0b63909` | Phase 2 renderer, accepted on Windows |
| `a15a951` | Phase 3 Unicode and input, accepted on Windows |
| `f7ca38c` | Phase 4 layout and dashboard |
| `8954b96` | Phase 5 design, animation and platform adapters |
| `0cc1f99` | Phase 5 widget kit, models and overlays |
| `2b9a4f7` | Phase 5 charts, gallery, benchmarks and regression tests |
| `b6f6f64` | Phase 6 implementation freeze including accessibility, MCP and semantic regression tests |

## Completed work

- **Phase 1.** Reproducible C++20 CMake target, modular headers, demo and assets, baseline tests, and explicit context teardown. Fixed standard menu selection.
- **Phase 2 typography.** FreeType rasterization, HarfBuzz shaping, installed font discovery, four font weights, logical sizing, and an antialiased GPU atlas. Windows prefers Segoe UI Variable or Segoe UI. The embedded Noto Sans fallback is redistributable.
- **Phase 2 renderer.** Renderer-independent indexed draw lists, preferred OpenGL 3.3 Core with GLSL and VAO/VBO/EBO batching, selectable OpenGL Legacy fallback, RAII image and atlas textures, DPI-aware nested clipping, ordered overlays, antialiased primitives, profiling, and a showcase and benchmark. The Windows Release benchmark at 10,000 widgets measured 18.898 ms Core and 53.611 ms Legacy on the RTX 3060. The full methodology and results are in the architecture record.
- **Phase 3 text.** Dynamic UTF-8, UAX #29 grapheme boundaries, UAX #9 paragraph and visual line runs, Arabic joining and mixed direction, script-aware font fallback, single- and multiline editing, wrapping and scrolling, selection, undo/redo, clipboard, masking, read-only mode, and validation and grapheme limits.
- **Phase 3 input.** Stable instance or explicit widget IDs, queued events, keyboard focus and Tab traversal, pointer capture, overlay priority and event consumption, and one-shot dialog results. Windows MCP visually verified Arabic and mixed-direction text, Russian, Chinese, Japanese and Korean samples, RTL selection, and popup/modal behavior in the Unicode showcase.

- **Phase 4.** Two-pass layout, constraints, scrolling, docking, state restoration, RTL placement, virtualization, layout showcase and benchmark.

- **Phase 5.** Reusable themed widget kit, native charts, virtual data views, dialogs, transitions, icons and an interactive gallery with diagnostics.

## Architecture and entry points

| Area | Where to work |
| --- | --- |
| Public API and frame lifecycle | `tinygui.h`, `novagui/detail/state.inl`, and `novagui/detail/window.inl`. Link `NovaGUI::NovaGUI`. |
| Draw commands and devices | `novagui/renderer.h`, `renderer.cpp`, `detail/draw_list.h`, `detail/render_device.h`, and `renderer_gl.cpp`. Widgets record indexed geometry. The selected device submits content, popups, menus, then modals. |
| Text shaping and rasterization | `novagui/typography.h`, `typography.cpp`, and `unicode.cpp`. Paragraph and line runs feed HarfBuzz, then FreeType and the shared atlas. Glyph geometry and caret positions use logical pixels. |
| Input and focus | `novagui/input.h`, `input.cpp`, and `detail/input_router.h`. The router queues GLFW events, assigns them to widget IDs using previous-frame registrations, and drops stale IDs. Caller-owned widget state stays outside the router. |
| Editing and controls | `detail/text_widget.inl`, `text_edit.inl`, `widgets.inl`, `menus.inl`, and `dialogs.inl` under `novagui/`. |
| Layout | `novagui/geometry.h`, `layout.h`, `layout.cpp`, `detail/layout.inl` and `examples/layout_showcase.cpp`. |
| Widget library | `novagui/design.h`, `design.cpp`, `platform.cpp`, `models.h`, `ui.h`, and `detail/{controls,navigation,data,charts}.inl`. |
| Executables and tests | `main.cpp`, `examples/renderer_showcase.cpp`, `examples/unicode_showcase.cpp`, and `tests/`. |

NovaGUI is a single-window immediate-mode framework. Initialize GLFW and use NovaGUI on the owning thread. Run `pollEvents → beginFrame → widgets → endFrame`, then call `shutdown()`. The three-argument `init` prefers Core and falls back to Legacy. Pass `RendererBackend::Core` or `RendererBackend::Legacy` to the four-argument overload to require a specific backend.

## Dependencies

| Dependency | Baseline and role |
| --- | --- |
| CMake, C/C++ toolchain, Git | CMake 3.24 minimum. C++20 for NovaGUI and a C compiler for fetched dependencies. Git fetches the pinned SheenBidi revision. |
| GLFW 3.4 and OpenGL | Windowing, events, clipboard and rendering. Core requires OpenGL 3.3. Legacy requests an OpenGL 2.1-compatible context. |
| FreeType 2.15.0 and HarfBuzz 12.3.2 | Pinned rasterization and shaping dependencies. Their notices are in [licenses/](licenses/). |
| utf8proc 2.11.0 | Unicode 17.0 extended grapheme data. [MIT and Unicode data notices](licenses/utf8proc.md). |
| SheenBidi 3.1.0 | Bidi algorithm at pinned commit `ad1e91b4fc0f70480bd817931c05699837b1b7fb`. [Apache 2.0 license](licenses/SheenBidi.txt) and [NOTICE](licenses/SheenBidi-NOTICE.txt). |
| stb_image and Noto Sans | Local image decoder and embedded fallback font. [Font license](assets/fonts/OFL-NotoSans.txt). Windows system fonts are read from the host. |

The default CMake build fetches pinned sources. Use `NOVAGUI_USE_SYSTEM_GLFW=ON`, `NOVAGUI_USE_SYSTEM_FREETYPE=ON`, or CMake's `FETCHCONTENT_SOURCE_DIR_<NAME>` options for already available dependencies. See [README.md](README.md) for platform development packages. NovaGUI uses no external GUI framework.

## Build and run

From the repository root with a C++20-capable compiler and Ninja on PATH:

```powershell
foreach ($config in 'Debug', 'Release') {
    $dir = "build/verify-$config"
    cmake -S . -B $dir -G Ninja "-DCMAKE_BUILD_TYPE=$config" -DBUILD_TESTING=ON -DNOVAGUI_TEST_GRAPHICS=ON
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    cmake --build $dir --parallel
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    ctest --test-dir $dir --output-on-failure
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
```

Omit `-G Ninja` to use the platform's default generator. With a multi-config generator, use `cmake --build <dir> --config Debug` and `ctest --test-dir <dir> -C Debug --output-on-failure`, then repeat for Release. Turn `NOVAGUI_TEST_GRAPHICS` off on a headless machine. The foundation and isolated clipboard tests remain available.

Top-level builds include `novagui_demo`, `novagui_showcase`, `novagui_unicode_showcase`, `novagui_layout_showcase`, and `novagui_widget_gallery`. The widget gallery accepts `--legacy` and `--benchmark`. With tests enabled, run `novagui_layout_benchmark` for CPU and storage measurements. Run the original demo from the executable directory so it finds its staged images. Run `novagui_showcase --benchmark` to benchmark both renderers, or pass `--core` or `--legacy` to select one. The Unicode showcase accepts `--legacy`, `--selection`, and `--modal`.

The accepted Windows builds used workspace-local LLVM-MinGW Clang 21.1.4, CMake 3.31.8, and Ninja 1.12.1. If these ignored directories still exist, `.phase1/` has the portable tools and `build/unicode-debug` and `build/unicode-release` have the configured trees. The accepted Release executables are in `build/unicode-release/final`. These paths are conveniences. A fresh checkout can use the commands above.

## Verification record

| CTest case | Windows 11 Debug | Windows 11 Release |
| --- | --- | --- |
| `novagui.foundation` | Pass | Pass |
| `novagui.clipboard` | Pass | Pass |
| `novagui.graphics_core` | Pass | Pass |
| `novagui.graphics_legacy` | Pass | Pass |
| `novagui.layout` | Pass | Pass |
| `novagui.widgets` | Pass | Pass |
| `novagui.widgets_core` | Pass | Pass |
| `novagui.widgets_legacy` | Pass | Pass |

The eight cases above were verified on Windows for Phase 5. The following notes describe Phase 3.

The additional HarfBuzz OpenType fixture check passed in both configurations. Desktop runs used GLFW 3.4, NVIDIA driver 617.42, and 125% scaling. Native context versions were OpenGL 3.3 Core and OpenGL 4.6 compatibility. The automated clipboard test uses GLFW's in-memory Null backend. A Windows MCP capture separately shows mixed-direction text pasted into the live multiline editor. The outside-popup click was observed to dismiss the popup without activating the underlying clear button.

Local screenshot artifacts are under `build/unicode-release/`: `unicode-showcase.png`, `unicode-selection.png`, `unicode-popup.png`, `unicode-modal.png`, and `unicode-clipboard.png`. Build outputs and screenshots are ignored by Git. Reproduce the visual states with the showcase if those files are unavailable. The Phase 3 results above are specific to Windows. See [the beta matrix](PHASE7.md) for subsequent hosted checks and graphics skips.

## Compatibility and known limits

- Existing `tinygui.h` includes and ordinary widget calls remain source-compatible when linked with the compiled target. `InputState::text` is now `std::string`. Pass `text.c_str()` to C APIs and treat cursor and anchor values as UTF-8 byte offsets. Prefer the edit operations when changing text. Clear both history lists after replacing an entire document directly.
- `init` installs GLFW input callbacks. Applications that replace the character or key callback should forward to `onChar` or `onKey` once. Those functions enqueue events. Use `replaceSelection` for synchronous programmatic edits. Supply explicit IDs for controls whose coordinates or labels change. Use `openConfirm(id, ...)` and `takeDialogResult(id)` for asynchronous dialogs.
- Rendering is deferred until `endFrame`. Direct fixed-function operations such as `Color::apply()` require Legacy. Textures are context-owned and become invalid on shutdown.
- Installed font coverage varies by machine. Wrapping uses practical break opportunities and grapheme fallback. Full UAX #14 line breaking, dictionary segmentation, exhaustive Unicode conformance, exact caret metrics inside typographic ligatures, and color emoji rendering remain open.
- GLFW handles committed text. The optional Windows IMM32 adapter adds preedit and caret positioning. Real IME composition and candidate placement still need hands-on verification.

## Next objectives

Continue with [open release gates](RELEASE_CHECKLIST.md), beginning with a clean Windows VM and actual CI runs. Keep deferred feature work in the 2.1 backlog.
