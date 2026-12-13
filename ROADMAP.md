# NovaGUI 2.0 roadmap

## Phase 1 — Foundation

Pin and verify the build dependency, retain the public API, divide the header by responsibility, test behavior and record the original and updated Windows runs. The project continues to use its fixed-function OpenGL pipeline.

## Phase 2 — Typography and rendering boundary

Modern typography is a Phase 2 deliverable. The FreeType and HarfBuzz
implementation supplies system-font discovery, a redistributable fallback,
logical font styles, and antialiased OpenGL atlas rendering for all existing
widgets. Windows DPI verification covers 100%, 125%, 150%, and 200%.

The renderer now records indexed geometry with texture ownership and logical
clipping. OpenGL 3.3 Core is preferred with a selectable Legacy fallback.
Phase 2 includes shared font atlases, nested clipping and ordered overlays,
the primitive showcase, benchmark tooling and Windows framebuffer tests for
both backends. Native Linux and macOS verification remains open.

Follow-on widget work includes modal input routing, dialog results,
focus ownership, Unicode editing and accessibility.
