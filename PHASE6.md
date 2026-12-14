# NovaGUI 2.0 Phase 6 feature freeze

This is the historical freeze record. See [Phase 7](PHASE7.md) for the beta SDK, static runtime packaging and current verification.

Local implementation checkpoint `b6f6f64` on `development/v2` closes feature development for 2.0. Phase 7 covers beta preparation. See the [roadmap](ROADMAP.md) for deferred 2.1 work.

**MCP is experimental and disabled by default.** This classification covers both modes and all tools, including unfinished or unverified client integrations. The Windows build option `NOVAGUI_BUILD_MCP` defaults to `OFF`. Even with it enabled, the gallery requires an explicit bridge flag. Windows UI Automation and IME support remain independently selectable.

## Try the widget gallery

Run `novagui_widget_gallery` with the options below. The gallery starts without an MCP bridge by default.

| Option | Behavior |
| --- | --- |
| `--inspector` | Shows the [developer inspector](docs/phase6/inspector.png) when the window is at least 940 × 560 logical units. |
| `--uia` | Exposes the widget tree to Windows UI Automation. |
| `--ime` | Enables Windows IMM32 composition and caret positioning. |
| `--mcp-readonly` | Allows a local MCP client to inspect the gallery. |
| `--mcp-interactive` | Also allows supported widget actions and theme changes. |

For MCP on Windows, configure with `-DNOVAGUI_BUILD_MCP=ON` and build the gallery and `novagui-mcp`. Configure the client to launch `novagui-mcp.exe` over stdio. Start the gallery separately with one MCP mode. Use `list_applications` to get the application ID for `get_widget_tree`.

## Widget data

The inspector, UI Automation and MCP share frame snapshots. Mark sensitive groups before emitting children. Use a public label for the group itself. Descendant names become role names. Publication clears values, descriptions, numeric ranges, selection and expansion state on sensitive nodes. The MCP bridge rejects frame capture when the tree contains sensitive nodes.

For large tables, keep an `AsyncQuery` alongside the table and call `refresh` on the UI thread each frame. A changed query supersedes pending work. Keep the referenced model data immutable and alive until the query object is destroyed. See [models.h](novagui/models.h).

## Windows validation

On Windows 11 Pro with LLVM-MinGW Clang 21.1.4, both Debug and Release built the demo and gallery. CTest passed 12/12 in each configuration with graphics and MCP enabled. Coverage included foundation, clipboard, Core and Legacy OpenGL smoke tests, layout, widgets, both widget renderers, Windows accessibility, native dialogs, semantic snapshots and MCP gallery interactions.

The freeze runs used C++20 and Node.js 26.13.0. Debug took 18.07 s and Release took 17.01 s. With the toolchain on PATH, repeat for each configured build directory using `cmake --build <dir>` followed by `ctest --test-dir <dir> --output-on-failure`.

| Desktop smoke check | Debug MCP built | Release MCP built | Release MCP off |
| --- | --- | --- | --- |
| Original demo | Pass | Pass | Pass |
| Renderer Showcase | Pass | Pass | Pass |
| Unicode and Input Showcase | Pass | Pass | Pass |
| Layout Showcase | Pass | Pass | Pass |
| Widget Gallery | Pass | Pass | Pass |

Each app opened a responsive window with its expected title and exited with code zero on close. This checks startup and shutdown only. The MCP test separately exercised gallery interactions, read-only rejection, default isolation, blocked actions and sensitive content handling. The MCP-off build had no registered tests.

**Packaging issue.** The separate dynamically linked Release build failed to start outside the toolchain environment with Windows error `0xC0000135`. Its imports include `libc++.dll`, `libunwind.dll` and `libwinpthread-1.dll`. Adding the LLVM-MinGW bin directory to PATH resolved all five launches. The MCP-enabled Release build used `-static`. Phase 7 must verify runtime dependencies on a clean machine.

## Known limits and unfinished validation

- MCP uses local Windows IPC and a stdio server. Requests are bounded by 64 KiB and replies by 4 MiB. Large trees or PNGs can exceed these limits. The bridge needs a running frame loop. Timeouts and cancellation are possible. Client interoperability, concurrent sessions and prolonged load remain unverified. Use trusted local clients and disposable data. Read-only access still permits inspection and eligible screenshots.
- Semantics describe emitted widgets. Virtualized rows outside the rendered range may be absent. Stable unique IDs, appropriate public labels and explicit sensitive marking matter. Custom drawing has no automatic semantic coverage. Automated UI Automation checks cover selected patterns. Full widget coverage, screen reader navigation and real IME composition and candidate positioning remain unverified.
- Linux, macOS and native MSVC were untested. Windows UI Automation, IMM32 and native Windows choosers do not establish equivalent support elsewhere. The non-Windows file chooser returns `Unsupported`.
- Async queries require stable model storage. Filtering remains byte-based and large indices and selections consume memory. Fixed row pitch, preorder tree rebuilds, integer numeric editing, basic pickers and single-series chart sampling remain [widget limitations](PHASE5.md#limits-and-recommendations-for-phase-6).
- Layout lacks wrapping flex lines, grid spans, variable-height virtualization and floating docks. Font availability, line breaking, ligature carets, color emoji, callback forwarding and renderer context ownership are covered in [compatibility notes](DEVELOPMENT_STATUS.md#compatibility-and-known-limits).
