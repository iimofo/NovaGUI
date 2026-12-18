# NovaGUI 2.0 Phase 5 technical report

## Scope and checkpoints

Local branch `development/v2`. The five Phase 4 CTest cases passed in both configurations before checkpoint `f7ca38c`. Phase 5 checkpoints are `8954b96` for design and platform code, `0cc1f99` for controls and models, and `2b9a4f7` for the gallery, chart rendering, benchmarks and tests. No remote publication or Phase 6 implementation.

## Public widget catalog

Include `tinygui.h`, link `NovaGUI::NovaGUI` and retain one [ui::Kit](novagui/ui.h) per design context. Pass a monotonic timestamp to `begin` once per frame. Use application-owned state and unique IDs, including across simultaneously visible containers. The [gallery](examples/widget_gallery.cpp) uses public methods and the Phase 4 tree. Search matches category names and component keywords. Narrow windows stack cards and allow scrolling.

| Module | Implemented functionality |
| --- | --- |
| [Design](novagui/design.h) | Light, dark, high contrast and system presets. Semantic colors, accent foreground selection, typography sizes and weights, spacing, padding, radii, border width, opacity, two-layer shadow elevation and animation duration. Runtime replacement and atomic JSON profile import. |
| [Controls](novagui/detail/controls.inl) | Standard, primary, quiet and danger buttons with optional icons, icon-only buttons, switches, checkboxes, radio groups, sliders and two-thumb ranges, signed integer editors and steppers, search and masked fields, date, time and color pickers. |
| [Navigation](novagui/detail/navigation.inl) | Single and multi-select menus, tooltips, split buttons, sidebar, breadcrumbs, toolbar, status bar, right-click and keyboard context menus, closable tabs, accordion, pagination, searchable command palette. |
| [Views](novagui/detail/data.inl) and [models](novagui/models.h) | Virtual table with header sorting, resizing, filtering, Ctrl and Shift selection and keyboard scrolling. Preorder expandable tree, virtual list, property editor callbacks, determinate and indeterminate progress, spinner and skeleton. |
| [Charts](novagui/detail/charts.inl) | Line, filled area, vertical and horizontal bars, pie, donut, sparkline and scatter. Configurable colors, formatter, category labels, axes, series key or slice legend, pointer and keyboard inspection. |
| Feedback | Toast, success/error banner, message and confirmation boxes, callback modal, popover and [Windows path choosers](novagui/platform.cpp). |
| Motion and icons | Time-based hover, fades, smooth, linear and ease-out curves, rectangle and RGBA interpolation, clipped expand/collapse and reduced motion. Original scalable vector icons drawn with NovaGUI primitives. |

## Contracts, compatibility and dependencies

- Theme profiles contain numeric JSON properties. Use `exportTheme` to obtain the complete schema. Import accepts partial known properties, dotted RGBA channels from 0 to 1 and numeric 0/1 reduced motion. An invalid profile leaves the current theme intact. The gallery reads and writes `theme.json` only on explicit button clicks.
- Text shaping, the font atlas and editing come from Phases 2–3. Theme layout direction mirrors controls and logical placement independently of paragraph direction. Focus, disabled behavior, event consumption and capture use the shared input router. The modal content callback runs on the modal layer. Close the active request before opening another.
- Existing cursor layout, legacy widgets and both renderer choices remain available with their original defaults. Applications opt into the new theme through the kit. No intentional source break. Rebuild all translation units for the extended context and router structures. The right mouse button now queues context events.
- No added third-party GUI, charting, JSON or icon library. The original vector drawings use the repository MIT license. No Microsoft icons or fonts are redistributed. Windows uses installed Segoe UI Variable. CMake links Windows system libraries Ole32, Uuid and Advapi32, plus Psapi for gallery memory sampling.
- Windows system mode samples the app color preference and high contrast when resolving the preset. Resolve it again after a system preference change. The synchronous Windows Shell dialog needs an STA-compatible UI thread. It returns a path or a status and performs no file I/O on that path. Other platforms currently resolve system to Light and return Unsupported for native dialogs.

## Automated validation

Windows 11 Pro build 26300, Ryzen 5 3600, GeForce RTX 3060, NVIDIA 617.42, Clang 21.1.4 LLVM-MinGW, C++20, GLFW 3.4, Ninja and CMake. Builds used the existing graphics-enabled `build/unicode-debug` and `build/unicode-release` configurations. The demo, existing showcases, widget gallery, benchmarks and tests built in both configurations.

| CTest case | Debug | Release |
| --- | --- | --- |
| novagui.foundation | Pass | Pass |
| novagui.clipboard | Pass | Pass |
| novagui.graphics_core | Pass | Pass |
| novagui.graphics_legacy | Pass | Pass |
| novagui.layout | Pass | Pass |
| novagui.widgets | Pass | Pass |
| novagui.widgets_core | Pass | Pass |
| novagui.widgets_legacy | Pass | Pass |
| Total | 8/8 in 2.51 s | 8/8 in 1.93 s |

[Widget tests](tests/widgets.cpp) cover themes and invalid imports, animation time and interruption, reduced motion, sorting, filtering, selection, a million-row view, date boundaries, disabled focus traversal, keyboard activation, popup dismissal, modal focus restoration, Escape and RTL slider input. They use explicit checks in Release.

The two graphics cases compare light/LTR and dark/RTL framebuffer regions against checked-in [light](tests/gallery-light.ppm) and [dark](tests/gallery-dark.ppm) PPM references. A 320 × 160 logical region is averaged into 80 × 40 RGB blocks. Mean absolute channel error must stay below 4 on a 0–255 scale. The Release comparison at native 125% density measured 0. The largest observed synthetic 100%, 150% or 200% viewport error was 0.163. These are renderer-density tests. Windows display scaling remained at 125%. Fixtures cover a representative controls panel. Only regenerate them deliberately from the repository root with `novagui_widget_test --record` after reviewing intended changes.

## Final Windows MCP interaction pass

The Release Core gallery was exercised after the final source changes. The captures below show only the application client area. Windows MCP supplied mouse, keyboard and window capture operations, with PowerShell for client-area capture and targeted window messages.

![Widget gallery with dark controls](docs/phase5/gallery-dark.png)

| Interaction | Visual evidence |
| --- | --- |
| Started in Light, opened the theme list, selected Dark, turned off Live sync and Notify me and dragged Volume left | [Initial controls](docs/phase5/gallery-controls.png), [popup](docs/phase5/gallery-menu.png), [changed controls](docs/phase5/gallery-dark.png) |
| Switched RTL on, then returned to LTR | [Mirrored controls and navigation](docs/phase5/gallery-rtl.png) |
| Switched chart pages | [Cartesian plots](docs/phase5/gallery-charts.png), [radial plots, sparkline and scatter](docs/phase5/gallery-donut.png) |
| Sorted Region, widened Project, scrolled the table and selected a row | [Initial table](docs/phase5/gallery-table.png), [changed table](docs/phase5/gallery-sorted.png) |
| Opened confirmation, clicked the underlying Controls navigation entry and verified that the modal stayed open over Feedback | [Before click](docs/phase5/gallery-confirm.png), [after click](docs/phase5/gallery-blocked.png) |
| Accepted confirmation, opened command search, typed cha and ran Charts | [Palette](docs/phase5/gallery-command.png), [filtered action](docs/phase5/gallery-search.png), [Charts after Enter](docs/phase5/gallery-keyboard.png) |
| Inspected the remaining component pages | [Inputs](docs/phase5/gallery-fields.png), [navigation](docs/phase5/gallery-navigation.png), [collections](docs/phase5/gallery-lists.png), [feedback](docs/phase5/gallery-feedback.png), [appearance](docs/phase5/gallery-appearance.png) |
| Selected high contrast, dragged the right edge from 1,425 to 1,099 client pixels wide and scrolled the stacked cards | [High contrast](docs/phase5/gallery-contrast.png), [narrow](docs/phase5/gallery-narrow.png), [scrolled](docs/phase5/gallery-scroll.png) |

Windows MCP's generic Enter and Escape shortcut attempts left the palette visible. A scan-coded Enter key message sent to the gallery window activated the filtered command. Automated router tests separately exercised Escape. Hardware keyboard behavior was not independently tested. Windows MCP confirmed foreground windows titled Open, Save As and Select Folder owned by the running gallery process. Each was dismissed without accepting a path. Successful path return, overwrite confirmation and filesystem operations were not tested.

## Release performance

Run `novagui_widget_gallery --benchmark` and repeat with `--legacy`. [Core output](docs/phase5/widgets-core.txt) and [Legacy output](docs/phase5/widgets-legacy.txt) are stored alongside the screenshots. Startup spans entry to main through the first swapped and synchronized gallery frame. It includes GLFW, device initialization, construction of gallery state with its 10,000 example records and first glyphs. Each backend had one startup observation. Working set is the Windows resident process sample in bytes, including application, native libraries and driver allocations. No peak memory claim.

| Artifact | Debug bytes | Release bytes |
| --- | ---: | ---: |
| novagui_widget_gallery.exe | 26,746,880 | 7,265,280 |
| libnovagui.a | 9,003,260 | 2,438,358 |

The static archive excludes code instantiated in consuming translation units and separately linked dependencies. Each rendering workload uses 24 warmups and 120 timed frames with vsync off. CPU is elapsed recording plus submission time. GPU uses the asynchronous OpenGL timer result. Frame time includes glFinish and excludes event polling and swaps. Throughput is synchronized benchmark work per second. CPU and GPU intervals may overlap.

| Gallery | Startup ms | Working set bytes | CPU ms | GPU ms | Draws | Frame ms | Frames/s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Core 3.3 | 227.269 | 77,713,408 | 0.804 | 0.172 | 69 | 1.441 | 694 |
| Legacy 4.6 | 232.806 | 97,300,480 | 1.526 | 0.182 | 69 | 1.798 | 556 |

The table has four columns and a 1,000 × 580 logical viewport. One additional row scrolls into view per frame. Every run rendered 17 visible rows and made 93 draws. Construction creates project strings and uses shared category labels. The working set was sampled immediately after dataset creation. Filtering timed a separate uncached search for Dubai after rendering. Unfiltered rendering does not build a sort or filter index.

| Backend | Rows | Construct ms | Working set bytes | CPU ms | GPU ms | Frame ms | Frames/s | Filter ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Core | 10,000 | 0.278 | 84,996,096 | 0.691 | 0.108 | 1.100 | 909 | 0.958 |
| Core | 100,000 | 3.089 | 87,584,768 | 0.690 | 0.101 | 1.091 | 916 | 9.594 |
| Core | 1,000,000 | 30.616 | 108,744,704 | 0.690 | 0.093 | 1.082 | 924 | 97.234 |
| Legacy | 10,000 | 0.278 | 109,195,264 | 0.954 | 0.042 | 1.147 | 872 | 0.952 |
| Legacy | 100,000 | 3.123 | 111,603,712 | 0.962 | 0.049 | 1.157 | 865 | 9.549 |
| Legacy | 1,000,000 | 31.075 | 133,210,112 | 0.964 | 0.042 | 1.148 | 871 | 98.122 |

## Limits and recommendations for Phase 6

These observations predate the [Phase 6 freeze](PHASE6.md). The [release report](PHASE7.md) compares the original measurements with the candidate.

- Virtual drawing stayed nearly constant across these row counts. Synchronous filtering reached about 97–98 ms for one million records. Prioritize asynchronous or provider-side sorting and filtering. Today the optional index stores source row numbers. Filtering uses byte-wise case folding, and stable sorting defaults to lexicographic comparisons or a supplied comparator.
- Tables and lists use fixed row pitch. Tree visibility rebuilds from the preorder sequence. Large selection ranges store individual indices. Callers must supply valid model storage and revision changes.
- Numeric controls edit integers. The pickers use Gregorian year/month/day and 24-hour hour/minute segments, plus RGB sliders. Calendar grids, locale-specific date and time formatting and advanced color spaces remain open.
- Charts show a single series per call. Cartesian sampling limits geometry but can miss narrow peaks. Pie and donut wedges share 180 angular steps. Consider a min/max envelope and higher precision for small categories.
- Expand keyboard and visual coverage across individual widget combinations. Add native accessibility semantics, IME integration and cross-platform dialog adapters. Linux, macOS and native MSVC execution remain unverified.
