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

## Phase 3 — Advanced typography, Unicode and input

UTF-8 editing, grapheme segmentation, mixed-direction layout and visual
navigation share the existing font and renderer stack. Phase 3 adds state
identities, focus traversal, capture, prioritized event routing, reliable
dialog results, and the Unicode and Input Showcase. Windows IME preedit
and candidate placement were investigated and remain future work.

## Phase 4 — Responsive layout

The opt-in layout tree, stack and flex distribution, grids, mirrored placement, scroll and split controls, dock persistence, virtual rows, dashboard and benchmarks are implemented locally on Windows. See [Phase 4 validation](PHASE4.md).

Open layout work includes variable-height virtualization, wrapping flex lines, grid spans and floating or multi-zone docks. Native Linux, macOS and MSVC validation remains open. Accessibility, expanded line breaking and native IME composition remain separate future work.

## Phase 5 — Professional widgets and design system

The opt-in design system, controls, navigation, virtualized views, charts, notifications, Windows choosers and gallery have local Windows builds. See [the report](PHASE5.md) for boundaries and evidence.

For future planning, prioritize cross-platform validation, accessibility semantics, IME support and asynchronous model queries. Phase 6 has not started.
