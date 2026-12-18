# Changelog

## 2.0.0-beta.2

- Mouse clicks now keep focus without leaving a ring in light and dark themes. Keyboard navigation restores the ring. Editable fields and high-contrast controls retain visible focus.

## 2.0.0-beta.1 — local candidate

- Fixed Windows SDK macro conflicts with Theme::small() and supported asynchronous cancellation and theme parsing on older Apple libc++.
- Prepared the documentation and generated API reference for https://novagui.mustafahashim.com/. SDK downloads remain on GitHub Releases.
- Added a relocatable CMake SDK, separate build configurations, version header, standalone consumers, release scripts and a local developer website with generated reference.
- Moved stb_image implementation into the library. Include a separate decoder if your code used internal vendor declarations. Public NovaGUI calls are unchanged.
- Fixed stale table results after callback exceptions and gallery cleanup on early adapter failure.
- Updated bundled FreeType to 2.15.0 for security fixes. Windows candidate applications link LLVM-MinGW runtime libraries statically.
- Preserved the Phase 6 feature freeze and default-off experimental MCP bridge. [Release notes](RELEASE_NOTES.md) cover migration and known limits.

## Unreleased — NovaGUI 2.0 Phase 6 feature freeze

- Froze the 2.0 feature set for public beta preparation. All Windows MCP tools are experimental and disabled by default at build time and gallery startup. See [validation and known limitations](PHASE6.md).

- Added widget snapshots, a live inspector, Windows UI Automation and optional local MCP tools. Menus, dialogs, list rows and dropdown options participate in the widget tree.
- Sensitive groups mask descendant names and values. Sensitive sliders suppress numeric range data and Windows range change events.
- Added opt-in Windows IME composition support and cancellable asynchronous table queries.

## Unreleased — NovaGUI 2.0 Phase 5

- Added the opt-in `tinygui::ui::Kit`, light, dark, system and high-contrast presets, JSON profile exchange, vector icons and reduced-motion transitions.
- Added themed inputs, navigation, command search, data views, indicators, native charts, popups, notifications and custom modal content.
- Added Windows file and folder choosers and a status result for unsupported platforms.
- Added `novagui_widget_gallery`, table and gallery benchmarks, routed widget tests and framebuffer regression fixtures for both renderers. Existing widget entry points remain available.

## Unreleased — NovaGUI 2.0 Phase 4

- Added an opt-in two-pass logical layout tree with stacks, flex distribution, grids, constraints, positioning, mirrored geometry, culling and fixed-pitch list virtualization.
- Added clipped panels, group boxes, vertical scrolling, draggable split sidebars, collapse and tab controls, logical docking and keyed state persistence.
- Added the Core Layout Showcase, standalone CPU and storage benchmark, layout tests and clipped-input graphics checks. Existing cursor layout and widget APIs remain available.

## Unreleased — NovaGUI 2.0 Phase 3

- Added UAX #29 grapheme segmentation, UAX #9 bidirectional runs, and installed-font fallback for multilingual shaping.
- Replaced 256-byte ASCII editing buffers with UTF-8 strings and added multiline wrapping, visual caret and selection, undo/redo, clipboard, and validated masked or read-only input.
- Added stable widget IDs, focus traversal, scroll and drag capture, overlay input blocking, and asynchronous dialog results.
- Added the Unicode and Input Showcase, Unicode and routing regressions, and an isolated GLFW clipboard round trip.

## Unreleased — NovaGUI 2.0 Phase 2 renderer

- Added an OpenGL 3.3 Core backend with indexed, batched triangle drawing and a selectable Legacy fallback.
- Routed the existing FreeType/HarfBuzz font atlas and widget images through managed renderer textures.
- Added antialiased rounded rectangles, borders, circles, triangles, lines, gradients and textured rectangles.
- Added nested framebuffer clipping, ordered overlay layers, and CPU/GPU renderer statistics.
- Added a showcase and a benchmark comparing both backends at 100, 1,000 and 10,000 widgets.

## Unreleased — NovaGUI 2.0 Phase 2 typography

- Replaced default pixel glyphs with FreeType antialiasing, HarfBuzz kerning and shaping, and DPI-aware OpenGL texture atlases.
- Added logical font roles, four weights, installed system-font discovery, and a bundled Noto Sans fallback under SIL OFL.
- Centered control text using line metrics, aligned input carets with glyph positions, and corrected logical-to-framebuffer clipping.
- Retained existing text function signatures and added logical-pixel font styles, alignment, and custom TTF/OTF loading. Header consumers now link the compiled `NovaGUI::NovaGUI` target.

## Unreleased — NovaGUI 2.0 Phase 1

- Added a C++20 CMake build, pinned GLFW 3.4 source, demo asset staging and CTest targets.
- Split the legacy implementation into internal headers while keeping `tinygui.h` and the `tinygui` API.
- Shared the context and menu positions across translation units and added explicit single-window shutdown.
- Fixed standard dropdown results being cleared before selection.
- Made rendering and measuring unsupported font bytes safe and used printable ASCII bullets in the demo.
- Added automated foundation checks and an optional desktop OpenGL smoke test.
