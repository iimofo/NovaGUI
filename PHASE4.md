# NovaGUI 2.0 Phase 4 technical report

Historical layout record. See [Phase 7](PHASE7.md) for the current SDK and platform matrix.

Local work on `development/v2` builds on Phase 3 checkpoint `a15a951`. No new dependency or intentional source break. The existing cursor helpers, widget calls, text system, GLFW loop and both OpenGL backends remain available. No Phase 5 work or publication.

## Implementation

- [Geometry](novagui/geometry.h) contains the shared logical coordinates. The [public layout API](novagui/layout.h) and [solver](novagui/layout.cpp) compile without a window, renderer or font engine. The immediate-mode widgets consume retained layout results.
- Measurement caches intrinsic sizes up the tree. Arrangement distributes space with min/max constraints, applies alignment and logical offsets, then computes scroll limits and visible rectangles. Clean frames return early. [Architecture](ARCHITECTURE.md#phase-4-responsive-layout) documents the rules.
- [Adapters](novagui/detail/layout.inl) draw panels and groups, scope clips, consume routed presses and wheel input, and capture divider and dock drags. The [showcase](examples/layout_showcase.cpp) selects four columns at 720 logical pixels of main content width and two below that. It keeps a single virtual scroll node for 10,000 deployment records.
- Save writes direction and versioned state for keyed nodes to `nova-layout.txt` in the working directory. Restore reads that file. Keys identify the split, both scroll views, the collapsible group and the tab selection. The application supplies structure, content and styles.

## Windows verification

Windows 11 Pro build 26300, AMD Ryzen 5 3600, LLVM-MinGW Clang 21.1.4, CMake/Ninja, C++20, GLFW 3.4 Win32/WGL, NVIDIA 617.42, Segoe UI Variable, 1.25 framebuffer density. Reused the existing configured `build/unicode-debug` and `build/unicode-release` trees with graphics tests on. Built the demo, all three showcases, benchmark and test targets. See [build instructions](DEVELOPMENT_STATUS.md#build-and-run) for clean configuration.

| CTest | Debug | Release |
| --- | --- | --- |
| foundation | Pass | Pass |
| clipboard, GLFW Null | Pass | Pass |
| graphics_core, OpenGL 3.3 | Pass | Pass |
| graphics_legacy, OpenGL 4.6 compatibility | Pass | Pass |
| layout | Pass | Pass |
| Total | 5/5 in 1.42 s | 5/5 in 1.19 s |

[Layout tests](tests/layout.cpp) cover intrinsic measurement, resizing, invalidation, nested stacks, percentage and weighted sizing, bounded growth and shrink, variable grid row heights, margins, alignment, aspect, offsets, mirrored coordinates, scroll limits and hit edges, culling, virtual ranges, split widths, tabs, collapse and transactional restore. [Graphics smoke tests](tests/graphics_smoke.cpp) also check clipped input and consumption on both devices.

## Release CPU and memory

Run `build/unicode-release/final/novagui_layout_benchmark.exe`. [Source](tests/layout_benchmark.cpp) and [local output](build/layout-benchmark.txt). Each size includes the root of a ten-column grid. After 50 warmups, each timed iteration alternates one leaf height between 24 and 25 and the viewport width between 1,000 and 1,001 at height 720. Windows GetProcessTimes measures aggregate kernel plus user CPU time. The mean includes mutation, partial measurement, full arrangement and culling. Construction, drawing and GPU work are excluded.

| Nodes | Iterations | Total CPU ms | Mean CPU ms | Retained bytes | Peak temporary bytes | Visible nodes |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | 300,000 | 1,125.000 | 0.003750 | 32,856 | 2,376 | 100 |
| 1,000 | 30,000 | 1,140.625 | 0.038021 | 260,184 | 23,976 | 281 |
| 10,000 | 3,000 | 1,250.000 | 0.416667 | 4,130,904 | 239,976 | 281 |

Storage comes from actual container capacities times element sizes plus the tree object. Temporary bytes track concurrent arrangement item buffers. These figures exclude allocator metadata, recursion stack, transient vector reallocations and unrelated process memory. Capacity growth explains the larger per-node allocation at 10,000. Results describe this workload on this machine.

## Windows MCP visual evidence

The local PNGs are under the ignored build directory. Desktop input used Windows MCP. Region capture reported a missing cv2 module, so window crops used Windows MCP PowerShell screen capture. The initial full desktop view was inspected without saving unrelated desktop content.

- [Wide dashboard](build/layout-wide.png) shows the final build, four cards, the list and traffic chart.
- [Scrolled and resized sidebar](build/layout-drag.png) shows cluster 68 at the top and two metric columns after moving the divider.
- [Docked](build/layout-docked.png) shows the list on the right after dragging the title.
- [RTL](build/layout-rtl.png) shows the same trailing dock on the left, reversed cards and controls, and readable English.
- [Narrow window](build/layout-narrow.png) shows two columns after dragging the window edge.

The interaction captures preceded final input-helper refactoring and the grid measurement correction. The sidebar width differed across the two drag captures. Automated tests verified width preservation through docking, restoration and mirroring. The exact pointer sequence and Save/Restore buttons were not rechecked on the final desktop build after the user took control.

## Remaining limits

- Single-line flex, equal-width grid columns, vertical scrolling and fixed-pitch virtual rows. No grid spans, floating windows, arbitrary docking zones or variable-height virtualization.
- The split places one sidebar on the logical leading or trailing edge. Multiple splits can be nested. The tree is append-only. Rebuild it and restore keyed state for structural replacement.
- Width-dependent content such as wrapped text requires application measurement and updated intrinsic sizes. Impossible constraints can clip content. Relative and absolute offsets can deliberately overlap.
- Dirty frames still visit the active tree during arrangement. Visible-region culling avoids painting offscreen nodes. Virtualization avoids constructing them.
- Linux, macOS, native MSVC and additional Phase 4 DPI settings remain unverified.
