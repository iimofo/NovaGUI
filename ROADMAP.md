# NovaGUI 2.0 roadmap

## Phase 1 — Foundation

Pin and verify the build dependency, retain the public API, divide the header by responsibility, test behavior and record the original and updated Windows runs. The project continues to use its fixed-function OpenGL pipeline.

## Phase 2 — Typography and rendering boundary

Modern typography is a Phase 2 deliverable. The FreeType and HarfBuzz
implementation supplies system-font discovery, a redistributable fallback,
logical font styles, and antialiased OpenGL atlas rendering for all existing
widgets. Windows DPI verification covers 100%, 125%, 150%, and 200%.

The remaining renderer work follows this sequence.

1. Add framebuffer and nested-clip tests and capture reference frames for text, image, overlay and control cases.
2. Design a renderer-neutral stream of triangles, text geometry, texture handles and clip rectangles. Define ownership, coordinate spaces and error reporting.
3. Route drawing through that boundary with the existing backend as a comparison path. Keep normal widget entry points stable.
4. Prototype an OpenGL core-profile backend with shaders, GPU vertex buffers and explicit blend and scissor state. Measure frame time, batch count and visual parity on all three operating systems before switching defaults.
5. Make context and resource duplication tests part of migration acceptance. Track dialog results, event routing, focus, Unicode and accessibility as distinct behavior work.
