# NovaGUI architecture

NovaGUI provides immediate-mode widgets. Applications own widget values and call the functions that draw and interact with them each frame. GLFW provides windowing and input. FreeType rasterizes glyphs, HarfBuzz determines their placement, and stb_image decodes images. NovaGUI renders its widgets through OpenGL 3.3 Core or the selectable compatibility backend.

| Module | Responsibility |
| --- | --- |
| `tinygui.h` | Public header and dependency assembly |
| `state.inl` | Shared context, widget state structs, colors |
| `window.inl` | GLFW lifetime, input sampling, frame setup, overlay dispatch and swap |
| `text_edit.inl` | Text editing and key handling |
| `drawing.inl` | Primitive and text drawing, font measurement and hit testing |
| `typography.cpp` | System font discovery, fallback, shaping, rasterization and GPU atlas ownership |
| `renderer.h`, `renderer.cpp` | Public primitive, texture and profiling API, logical clipping and ordered draw recording |
| `detail/draw_list.h`, `detail/render_device.h` | Backend-neutral indexed geometry, draw commands and device interface |
| `renderer_gl.cpp` | OpenGL devices, shaders, streaming buffers, texture lifetimes and GPU timer queries |
| `images.inl` | Texture upload, file decoding, checkerboard fallback and image drawing |
| `widgets.inl` | Controls, tabs, lists and dropdowns |
| `layout.inl` | Cursor-based layout and layout wrappers |
| `menus.inl`, `dialogs.inl` | Overlay drawing and interaction |

The implementation fragments are included from `tinygui.h`. Link the CMake target `NovaGUI::NovaGUI` for the compiled typography engine and its dependencies.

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
draw glyphs from this same atlas. The legacy
single-line text input still edits printable ASCII. Full bidirectional
paragraph layout and Unicode editing are separate work.

On Windows and X11, NovaGUI factors monitor content scale out of window
and pointer coordinates. On macOS and Wayland it uses GLFW's logical window
coordinates. In either case, framebuffer density determines glyph resolution
and scissor coordinates. Widget clips intersect and restore the parent clip.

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
parent widget. This layer system governs drawing, and widget input keeps its
existing hit-testing behavior.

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

Use the single-window API on the thread that initializes GLFW. After `init`, applications register the existing GLFW character and key callbacks, then run `pollEvents → beginFrame → widgets → endFrame`. The window viewport uses framebuffer pixels and the projection uses logical window units. `endFrame` draws the standard menu and modal overlays before swapping buffers. `shutdown` terminates GLFW and resets the global context. Destroying its OpenGL context releases textures. This lifecycle assumes NovaGUI owns GLFW for the process.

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
