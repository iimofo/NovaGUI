# NovaGUI architecture

## 2.0.0-beta.1 build and ownership

The installed target is `NovaGUI::NovaGUI`. Use one compiler, runtime and configuration per prefix. The `tinygui.h` entry point brings in inline controls and context state. Compiled modules own devices, typography, the image decoder, query workers and Windows adapters. In particular, `novagui/images.cpp` instantiates stb_image once. Keep UI and rendering on the GLFW thread. Native Windows shared libraries are outside this candidate's ABI boundary.

### Phase 6 services

- A semantic session collects frame nodes by stable ID. Publication redacts sensitive values and creates a shared immutable snapshot. Windows UI Automation reads through a synchronized channel. Widget actions are queued and rechecked against the active frame. IMM32 maintains preedit state independently of committed GLFW characters.
- AsyncQuery copies model descriptors and uses a single worker with a stop token. Callbacks and string views still borrow provider data. Changing the requested key cancels superseded work. The UI thread installs the latest completed index. Destruction joins the worker.
- The optional Windows MCP server exchanges bounded messages with the gallery over local named pipes. Inspecting and acting require explicit runtime modes. See [limitations](PHASE6.md) and the [audit](PHASE7.md).

The historical design records below describe the implementation at each checkpoint.

NovaGUI provides immediate-mode widgets. Applications own widget values and call the functions that draw and interact with them each frame. GLFW provides windowing and input. FreeType rasterizes glyphs, HarfBuzz determines their placement, and stb_image decodes images. NovaGUI renders its widgets through OpenGL 3.3 Core or the selectable compatibility backend.

| Module | Responsibility |
| --- | --- |
| `tinygui.h` | Public header and dependency assembly |
| `state.inl` | Shared context, widget state structs, colors |
| `window.inl` | GLFW lifetime, input sampling, frame setup, overlay dispatch and swap |
| `text_edit.inl` | Text editing and key handling |
| `input.h`, `input.cpp`, `detail/input_router.h` | UTF-8 edit state and history, widget identity, event ownership and clipboard commands |
| `text_widget.inl` | Caret geometry, selection, scrolling and rendering for edit controls |
| `unicode.cpp` | UTF-8 decoding, grapheme segmentation and bidi paragraph and line resolution |
| `drawing.inl` | Primitive and text drawing, font measurement and hit testing |
| `typography.cpp` | System font discovery, fallback, shaping, rasterization and GPU atlas ownership |
| `renderer.h`, `renderer.cpp` | Public primitive, texture and profiling API, logical clipping and ordered draw recording |
| `detail/draw_list.h`, `detail/render_device.h` | Backend-neutral indexed geometry, draw commands and device interface |
| `renderer_gl.cpp` | OpenGL devices, shaders, streaming buffers, texture lifetimes and GPU timer queries |
| `images.inl` | Texture upload, file decoding, checkerboard fallback and image drawing |
| `widgets.inl` | Controls, tabs, lists and dropdowns |
| `layout.inl` | Cursor-based layout, scoped clips, panels and interaction adapters |
| `menus.inl`, `dialogs.inl` | Overlay drawing and interaction |

The implementation fragments are included from `tinygui.h`. Link the CMake target `NovaGUI::NovaGUI` for the compiled typography engine and its dependencies.

## Phase 5 design and widgets

- `novagui/design.h` and `design.cpp` define semantic colors, font sizes, geometry, theme profiles, easing and time-based transitions. `platform.cpp` isolates Windows app-theme lookup and COM file choosers. Theme JSON uses a flat, version-independent set of numeric properties, including dotted RGBA channels and 0 or 1 for reduced motion. Import validates into a temporary copy. Unknown or duplicate keys fail. The active profile remains unchanged on failure.
- `novagui/ui.h` exposes `tinygui::ui::Kit` through `tinygui.h`. Applications retain the kit, set direction independently of paragraph direction and supply monotonic seconds once per frame. Hover transitions expire after inactivity. Collapsing content uses a paint and hit clip. Widgets do not rebuild the layout tree for hover effects.
- `detail/controls.inl`, `navigation.inl` and `data.inl` implement the public methods. The Phase 3 router keeps focus, capture and layer ownership. Right-button presses enter the context-menu path. Custom modal ownership persists across frames. Submit the active modal every frame, including when its opener is hidden, and close it with `closeModal()`. Popup menus use one focus owner and a keyboard cursor. The text editor takes an optional palette through the new internal rendering path. The legacy calls and style defaults are unchanged.
- `models.h` separates data ownership from table state. Callers keep headers and returned UTF-8 string views valid. Retain the model or supply a stable identity for recreated views. Increment revision when content, column metadata or ordering changes. Revision changes clear positional selection. Unfiltered unsorted rows map directly to source indices. Sorting and filtering rebuild an index on demand. The table uses Phase 4 visible ranges. Trees use pre-order nodes with depth starting at zero.
- `detail/charts.inl` consumes spans of finite points. Draw recording bounds geometry by display width or height, with one bounds scan per frame. Shared-edge mesh triangles avoid internal antialiasing seams in translucent areas and radial plots. Both backends use the same draw lists. Icons use original vector geometry in logical units.
- [Phase 5 validation](PHASE5.md) describes the widget tests, screenshot baselines, performance protocol and remaining limits.

## Phase 4 responsive layout

`novagui/geometry.h` shares logical rectangles, points and the leading-edge convention. `novagui/layout.h` and `layout.cpp` depend only on geometry and the standard library. A caller retains a tree and addresses nodes by insertion ID. Adding nodes may invalidate references. Keep IDs between frames. The root fills the supplied viewport.

1. Measurement visits active children before their parents. Leaves take intrinsic dimensions supplied by the caller, for example from `measureText`. Auto sizes include padding and in-flow child margins and gaps. Grid rows take the tallest measured child in each row. Absolute children contribute no flow space. Percentage and weight dimensions use natural content until the parent has a definite size.
2. Arrangement resolves percentage units in the parent content box (in grids, the cell width), then distributes remaining main-axis space by weight or grow. Shrink uses the shrink factor times the base size. Items reaching bounds stop participating. Set shrink explicitly for flexible fixed sizes. Align with horizontal or vertical on the cross axis and justify on the parent main axis. Aspect is width divided by height. Explicit constraints can take precedence over a ratio. Grids use equal-width columns and content-height rows. Flex is a single horizontal line. Columns support the same distribution vertically.
3. The logical start and end insets, relative x offsets and absolute positions resolve through `leadingX`. Positive x moves toward the trailing edge. Relative offsets preserve flow reservations. Explicit offsets or visible overflow can intentionally overlap. Clip and Scroll intersect descendants with the padded content box. Vertical scrolling translates bounds before clip intersection. Box hit tests use half-open visible rectangles. `painted()` lists visible nodes in painter order. The renderer converts logical clips to scissor pixels.
4. A split takes two children, sidebar first. Its gap is the drag target. The stored width and logical dock side survive resizing. Tabs expose one child by index. A collapsed group keeps only its first child. Submit scroll handlers inside out. The input helpers reuse existing focus and capture. Save and restore serialize mutable state by unique nonzero keys in a versioned text stream. Rebuild the topology and styles in the application. Restore validates records before applying them and ignores unknown keys.
5. Style changes invalidate the node and its measured ancestor chain. Pure scroll, direction and viewport changes reuse intrinsic measurements. Identical inputs skip both passes. A changed layout arranges the active tree, even when painting is culled. For long fixed-pitch lists set intrinsic height to count times pitch and draw only the half-open range from `visibleRows`. See [Phase 4 validation](PHASE4.md).

## Typography

The role defaults are 14 px body, 14 px button, 13 px menu, 14 px sidebar,
20 px semibold section, 28 px semibold heading, and 12 px caption. Size
and metrics use logical pixels. `measureText` exposes line height, first
baseline, descent and advance width. `alignedLabel` positions a whole
text block in the supplied rectangle. Legacy scale 2.0 maps to 14 px.

The engine discovers font files in standard system and per-user font
directories. It prefers Segoe UI Variable or Segoe UI on Windows,
Helvetica regular on macOS, and Noto Sans or DejaVu Sans where available
on Linux. It uses embedded, SIL OFL Noto Sans for unavailable faces
and missing glyphs. The engine sets weight axes for variable fonts and
selects installed weight-specific files where available. An explicit
static font file supplies the face in that file. Windows fonts are read
locally and are excluded from the repository.

HarfBuzz shapes UTF-8 runs in logical units. FreeType renders grayscale
glyph coverage at the current framebuffer density. Atlas pages are cached
by glyph, size, weight and face, and are invalidated when density changes.
NovaGUI deletes texture pages before destroying its context. Both renderers
draw glyphs from this same atlas.

On Windows and X11, NovaGUI factors monitor content scale out of window
and pointer coordinates. On macOS and Wayland it uses GLFW's logical window
coordinates. In either case, framebuffer density determines glyph resolution
and scissor coordinates. Widget clips intersect and restore the parent clip.

## Phase 3 Unicode and input

`InputState::text` is an owned `std::string` containing UTF-8. Use
`text.c_str()` at a C API boundary. Existing `input` calls still work.
The overload with `TextInputOptions` adds layout direction, font and language,
read-only and password modes, grapheme-count limits, and edit validation.
`textArea` reuses the same state, can wrap, and scrolls on both axes. Edits
validate the whole proposed value before mutation. Undo and redo store
bounded edit deltas and byte-offset cursor state. External replacement of
`text` is supported. Clear the history when replacing an entire document.

utf8proc 2.11.0 supplies UAX #29 extended grapheme boundaries (Unicode 17.0
data). SheenBidi 3.1.0 resolves UAX #9 embedding levels for each paragraph
and visual runs for each wrapped line. HarfBuzz shapes script- and
direction-specific runs. FreeType and the existing atlas remain responsible
for rasterization. Missing glyphs try the bundled font and installed
script-appropriate families. Optional font language tags influence CJK
fallback. Runs retain UTF-8 byte ranges, and each grapheme has visual
caret positions. RTL fields navigate visually and preserve affinity when
a logical boundary appears at two visual positions. A mixed selection
can draw several visual rectangles while preserving logical clipboard order.
Caret positions inside a multi-grapheme typographic ligature are apportioned
by advance. Wrapping uses whitespace, hyphens, CJK break opportunities and
a grapheme fallback. Dictionary segmentation, full Unicode line breaking,
color emoji atlases and an exhaustive Unicode conformance suite are open.

GLFW callbacks queue committed characters, key presses and repeats, pointer
presses/releases and scroll events. The router uses stable IDs and the
previous frame's focus order to deliver events, then expires IDs that were
not submitted this frame. Input-state identities are generated per instance.
Provide a stable explicit ID for controls that move or change visible
labels. Legacy positional controls derive IDs from their kind, position
and any label used for identity.
Capture stays with the focused drag owner until release or focus loss.
Modal, menu, and popup priority prevent click-through, including when an
outside click dismisses a popup. Focus returns to the prior owner after
modal dismissal. `openConfirm(id, ...)` and `takeDialogResult(id)` deliver
asynchronous results once. Registration and events are window-thread-only.

Paragraph direction (`Auto`, `LTR`, `RTL`) is independent of UI layout
direction. `LayoutDirection` and `leadingX` establish the leading-edge
coordinate convention used by Phase 4.

### Windows IME investigation

GLFW 3.4 dispatches Win32 `WM_CHAR` and `WM_UNICHAR` as Unicode text
callbacks. NovaGUI accepts committed code points through that path.
GLFW's public callbacks expose no composition text, candidate geometry,
or composition-caret interface. On Windows an optional future adapter could
retain GLFW's window procedure, observe `WM_IME_COMPOSITION` for
`GCS_COMPSTR` and `GCS_RESULTSTR`, and anchor the native candidate window
to the editor caret in screen pixels. It would need to coordinate the result
with `WM_CHAR` to avoid double insertion. Compare IMM32 with TSF before
choosing an adapter. Native preedit, candidate placement, and live IME
composition were not implemented or validated in this phase.
[GLFW text input](https://www.glfw.org/docs/3.4/input.html#input_char) ·
[Win32 composition messages](https://learn.microsoft.com/en-us/windows/win32/intl/wm-ime-composition)

### Phase 3 dependencies

- [utf8proc MIT and Unicode data notices](licenses/utf8proc.md).
- [SheenBidi Apache 2.0](licenses/SheenBidi.txt) and [upstream notice](licenses/SheenBidi-NOTICE.txt).

### Phase 3 verification

Windows 11 Debug and Release built with Clang 21.1.4 and each passed all
four CTest cases. The test suite includes grapheme and bidi cases, bounded
editing and selection, focus expiry and navigation, an isolated GLFW Null
clipboard round trip, and real Core and Legacy graphics tests for queued
Unicode input, modal results, and overlay input blocking. The OpenType
fixture check also passed in both configurations.

At 125% Windows scaling, Windows MCP captured multilingual rendering,
an RTL selection, an open direction popup, and a confirmation modal.
An outside click over the clear button dismissed the popup without opening
the confirmation. The next click opened the modal. A captured showcase frame
also displayed mixed-direction clipboard text pasted into the multiline
editor. Native Linux and macOS execution remains unverified.

## Phase 2 renderer

The three-argument `init` prefers Core and tries Legacy if context or
renderer initialization fails. The four-argument overload selects a backend
explicitly. Both use the same window loop, fonts, widget layout, and painter's
order. Use NovaGUI on its GLFW context thread. Direct fixed-function OpenGL
interop, including `Color::apply()`, is available only on the Legacy backend.
NovaGUI drawing calls enqueue geometry until `endFrame`.

The recorder tessellates convex primitives and stroke contours into indexed
triangles. A framebuffer-density-dependent coverage fringe antialiases
geometry. Each command carries an index range, a texture reference, and an
intersected logical clip rectangle. Content, widget popups, menus and modals
are submitted in that order, while commands within each layer retain their
order. Popup drawing starts with a viewport clip so it can extend beyond the
parent widget. The draw order is separate from the Phase 3 input router's
ownership and consumption rules.

Core streams vertices and 32-bit indices through a VBO and EBO associated
with a VAO. GLSL 330 transforms logical coordinates, interpolates vertex
colors, and samples RGBA images or single-channel glyph coverage. Adjacent
compatible commands share one indexed draw, including solids interleaved
with glyphs from the same atlas page. A change of clip, layer, or sampled
texture can split a batch. Legacy submits the same indexed triangles with
fixed-function state. Both convert logical clips into framebuffer scissors
when submitting.

RGBA images and grayscale atlas pages use shared RAII texture handles.
Draw lists retain references through submission, and device teardown
invalidates remaining handles before destroying the context. Call
`textureValid` before reusing any handle across a renderer restart.

`rendererStats` reports submissions, backend draws, vertices, triangles,
streamed geometry bytes, CPU recording and submission times, and the latest
GPU timer sample when enabled with `setGpuProfiling`. GPU timing is optional
and asynchronous, so the value describes a recently completed frame.

The `novagui_showcase` target demonstrates primitives, alpha compositing,
nested clips, typography and interactive widgets. Use `--core` or `--legacy`
to compare them and `--benchmark` for both backends. Benchmarks render the
same grid of real button and checkbox widgets to a hidden framebuffer.
They warm 12 frames per size, measure 60, disable vsync, and time recording
through `glFinish` without swapping. Reported throughput is GPU-synchronized
workload throughput, independent of monitor refresh.

### Phase 2 renderer verification

Windows 11 Debug and Release each passed all three CTest cases with
Clang 21.1.4. The graphics tests explicitly create Core and Legacy
contexts, read back glyph coverage and nested clipping, check modal
ordering and compatible batch counts, and verify texture handle invalidation
and context reinitialization. Windows MCP displayed both showcase backends
and captured the Core modal and the Legacy widget popup.

Release benchmark host: Ryzen 5 3600, GeForce RTX 3060, NVIDIA driver
617.42, and a 1375 × 925 framebuffer at 125% Windows scaling. Core reported
OpenGL 3.3.0 and Legacy reported OpenGL 4.6.0 compatibility.

| Widgets | Backend | Mean ms | P95 ms | CPU record ms | CPU submit ms | GPU timer ms | Draws | Triangles |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | Core | 0.343 | 0.537 | 0.169 | 0.006 | 0.058 | 1 | 1,620 |
| 100 | Legacy | 0.631 | 0.848 | 0.165 | 0.118 | 0.091 | 180 | 1,620 |
| 1,000 | Core | 2.400 | 2.791 | 1.650 | 0.045 | 0.620 | 1 | 16,200 |
| 1,000 | Legacy | 5.445 | 5.678 | 1.633 | 1.245 | 3.195 | 1,800 | 16,200 |
| 10,000 | Core | 18.898 | 19.348 | 16.165 | 0.602 | 0.800 | 1 | 162,000 |
| 10,000 | Legacy | 53.611 | 54.565 | 16.203 | 12.271 | 36.153 | 18,000 | 162,000 |

CPU submission and GPU query intervals can overlap. The frame total comes
from the separate synchronized wall-clock measurement. The homogeneous
benchmark uses one clip and one font atlas page, so its Core draw count
represents that workload. The interactive Core showcase typically recorded
nine draws at rest with multiple textures, clips and layers.

### Phase 2 typography verification

Windows 11 Release built with Clang 21.1.4, GLFW 3.4.0 and NVIDIA
OpenGL 4.6. The foundation and graphics smoke tests passed. Custom font
loading was exercised with Noto Sans TTF and the AdobeVFPrototype OTF fixture
from the fetched HarfBuzz source. The smoke test checked antialiased pixels
in the OpenGL framebuffer and nested clip restoration.

| Windows display scale | Native window DPI | Windows MCP screenshot inspected | Graphics smoke |
| --- | --- | --- | --- |
| 100% | 96 | Yes | Pass |
| 125% | 120 | Yes | Pass |
| 150% | 144 | Yes | Pass |
| 200% | 192 | Yes | Pass |

Segoe UI Variable was reported by the running smoke tests. The original
Windows resolution and scale were restored after testing. The 200% screenshot
was captured at 2560 × 1440, and Windows MCP downsampled the image.
Linux and macOS runtime verification remains open.

Use the single-window API on the thread that initializes GLFW. `init` installs input callbacks. Applications run `pollEvents → beginFrame → widgets → endFrame`. Applications that override the character and key callbacks can continue forwarding to `onChar` and `onKey`. The window viewport uses framebuffer pixels and the projection uses logical window units. `endFrame` draws the standard menu and modal overlays before swapping buffers. `shutdown` terminates GLFW and resets the global context. Destroying its OpenGL context releases textures. This lifecycle assumes NovaGUI owns GLFW for the process.

## Phase 1 findings and proposed fixes

| Area | Finding | Disposition |
| --- | --- | --- |
| Build | Manual linker flags, platform-specific instructions and a checked-in Windows DLL made dependency selection implicit. | CMake pins GLFW source and links imported targets. The existing DLL is kept for legacy users. |
| Context | Header-local context and menu positions could differ by translation unit. Window creation failure skipped termination. Normal exit had no explicit teardown, and rerunning initialization could retain stale textures. | Phase 1 shares inline state, handles failure, guards duplicate initialization and adds explicit shutdown. |
| Header linkage | stb implementation compiles inline in each translation unit. Inline wrappers reference TU-local vendor symbols, leaving a potential one-definition-rule issue even though the shared-context test passes. | Move vendor implementations behind compiled interfaces, and design a compatibility path for direct header consumers. |
| Font | The vendor font indexes an ASCII table. Passing non-ASCII bytes could read outside the table, and Home rendered visibly corrupted feature labels. The vertex buffer lacked explicit float alignment. | Phase 1 bounds the vendor input alphabet and aligns the buffer. A future Unicode text system should replace the per-byte fallback and fixed glyph buffer. |
| Menus | The bar used to clear the active menu before its dropdown could handle a click. Overlay clicks can still reach controls below, and custom menus share state with automatic standard menus. | Phase 1 fixes selection ordering. Introduce explicit overlay routing, input consumption and custom menu ownership. |
| Dialogs | `confirm` resets the result when reopened. The demo calls it on the opening click, so a later OK never reaches that caller. Other controls can still receive input behind modals. | Model open and completed requests explicitly, and capture input for the topmost modal. |
| Text input | `activeInput` is a borrowed pointer that can outlive a caller's widget state. A hidden input can retain focus. Public text and selection fields can violate buffer invariants. Clipboard shortcuts advertised by the README are absent. | Use frame-scoped focus tracking and widget identity, validate editable state, and implement clipboard and Unicode separately. |
| Pointer and controls | Polled mouse state can miss a full press/release pair. Sliders lack drag capture and divide by zero for equal bounds or zero-width active tracks. Adjacent inclusive hit areas can both claim a click. | Queue transitions, capture an active widget, validate range/geometry and define edge ownership. |
| Dropdown and layout | `simpleDropdown` shares a function-static open flag. List boxes expose only rows that fit with no scrolling. Horizontal layout advances labels by zero width, and the demo fixes the settings panel at 600 logical pixels. | Introduce per-control state, scroll and keyboard behavior, measured layout and viewport-aware placement. |
| Scissor and state | Scissors use logical sizes directly as pixels. A child clip replaces its parent and disables it on exit. Widgets alter blend, texture, matrix and client-array state. | Add intersecting clip rectangles converted to framebuffer pixels, and define the renderer's state contract. |
| Images | Upload assumes valid RGBA input and marks the cache entry loaded without checking allocation or upload. The checkerboard can overflow the allocation arithmetic for large sizes. CPU buffers rely on manual cleanup. Cache names provide no replacement or eviction. | Validate dimensions and sizes, use RAII for decoded pixels, report upload failure, and specify texture ownership and eviction. |
| Rendering | `glBegin/glEnd`, `GL_QUADS`, fixed-function color and texturing, matrix stacks, `glOrtho`, client-side vertex arrays, and `GL_CLAMP` depend on legacy GL. Per-widget draw calls and redundant state changes limit batching. | Specify a draw-command boundary and image baseline before introducing a core-profile backend. |
| Platform | macOS legacy GL usage is intentional for this phase. High DPI and minimization need tests, including zero-sized drawables. | Gate later changes on native Windows, Linux and macOS runs with desktop smoke checks. |

## Phase 1 verification record

Baseline commit `7982d6d` on `development/v2` contained the demo, the public
implementation header, two stb dependency headers, a GLFW DLL, two demo JPEGs,
a screenshot, the README and the MIT license. The host reported Windows
build 26300, display version 26H2, and the legacy registry product string
`Windows 10 Pro`. Git 2.56.1 was present. MSVC, GCC, Clang, CMake, Ninja and
vcpkg were absent from PATH, and the inspected Windows Kits paths did not
contain the SDK headers. Verification used a workspace-local LLVM-MinGW
Clang 21.1.4 x64 UCRT toolchain with MinGW-w64 headers and import libraries,
CMake 3.31.8 and Ninja 1.12.1. The OpenGL smoke test reported OpenGL 4.6.0
on NVIDIA driver 617.42 and GLFW 3.4.0 with Win32/WGL.

| Check | Observed result |
| --- | --- |
| Original demo, built manually as C++20 from the original sources | Built and launched. Both JPEGs decoded. Windows MCP captured corrupted Home feature labels. |
| Initial CMake build after the module split | Built the demo and passed the foundation test. |
| Debug with local GLFW source override | 2/2 tests passed after the lifecycle, text and menu fixes. |
| Clean Release with default GLFW download and hash check | 2/2 tests passed. Updated demo launched, displayed readable Home labels and decoded both staged JPEGs. |
| Windows MCP interaction | Initial widget click attempts were interrupted when desktop control was reclaimed. No complete manual widget matrix was recorded. |
| Linux, macOS and MSVC | Build and foundation-test jobs are defined in the CI matrix. They were not executed during this validation. |

The foundation test covers cross-translation-unit context identity, hit testing,
layout, text selection and editing, input capacity, font fallback measurement
and one-shot menu results. The graphics test creates a real GLFW/OpenGL window
and directly supplies pointer state to exercise File → Exit, checkbox toggling,
slider midpoint, progress and glyph drawing, JPEG and checker texture rendering,
alert dismissal, GL error checks and shutdown/reinitialization.
