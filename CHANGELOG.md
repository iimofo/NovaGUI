# Changelog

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
