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
dialog results, and the Unicode and Input Showcase. Phase 6 added an opt-in Windows IME adapter.

## Phase 4 — Responsive layout

The opt-in layout tree, stack and flex distribution, grids, mirrored placement, scroll and split controls, dock persistence, virtual rows, dashboard and benchmarks are implemented locally on Windows. See [Phase 4 validation](PHASE4.md).

See the 2.1 backlog for deferred layout and typography work.

## Phase 5 — Professional widgets and design system

The opt-in design system, controls, navigation, virtualized views, charts, notifications, Windows choosers and gallery have local Windows builds. See [the report](PHASE5.md) for boundaries and evidence.

## Phase 6 — Accessibility, automation and asynchronous queries

[Phase 6](PHASE6.md) is frozen at local implementation checkpoint `b6f6f64`. Preserve the semantic tree, inspector, Windows UI Automation, IME adapter, async queries and experimental MCP tools. MCP stays disabled by default.

## Phase 7 — Public beta preparation

The [2.0.0-beta.1 local candidate](PHASE7.md) is feature-frozen. Public distribution requires owner approval after review of the [release gates](RELEASE_CHECKLIST.md).

- [x] Package the C++20 SDK, headers, libraries, assets, dependency information and licenses. Build a separate consumer using `tinygui.h` and verify runtime dependencies without a developer PATH.
- [x] Repeat Debug and Release tests, Core and Legacy graphics checks, and demo and showcase launches. Check both the default build and the optional Windows MCP configuration.
- [ ] Validate Windows with native MSVC and LLVM-MinGW, then Linux and macOS. Publish a support matrix with actual results and platform exclusions.
- [ ] Check screen reader navigation and real IME composition on Windows. Document gaps, triage regressions and resolve release blockers.
- [ ] Verify installation and quickstart instructions, API and migration notes, experimental flags, known issues and beta release notes. Review candidate artifacts before public distribution.

## NovaGUI 2.1 backlog

Deferred enhancements are outside the 2.0 beta scope.

- Expand MCP client compatibility, large-response handling, concurrency testing and platform transports. Reassess experimental status after validation.
- Extend semantic coverage and accessibility patterns, native accessibility and IME adapters, file choosers and system theme integration across platforms.
- Improve provider-side queries, Unicode filtering, large selections and variable-height virtualization.
- Evaluate wrapping flex layouts, grid spans, floating and multi-zone docks, advanced line breaking, ligature carets and color emoji.
- Expand numeric and localized picker controls, chart series and sampling fidelity, and keyboard and visual coverage across widget combinations.
