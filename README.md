# NovaGUI 2.0.0-beta.1

NovaGUI is an independent C++20 immediate-mode desktop GUI framework. It uses GLFW for windows and input, OpenGL for graphics and a compiled text stack for Unicode. The 2.0 feature set is frozen. Windows x64 beta archives are unsigned. Verify the SHA-256 manifest before extraction.

[Download the public beta](https://novagui.mustafahashim.com/download) ? [GitHub pre-release](https://github.com/iimofo/NovaGUI/releases/tag/v2.0.0-beta.1) ? [Documentation](https://novagui.mustafahashim.com/)

Choose the Windows x64 LLVM-MinGW Debug or Release SDK, or download the applications to try the demos. For MSVC, Linux and macOS, build from source. Windows MCP is experimental, disabled by default and available separately.

## What's new in NovaGUI 2.0

- Build responsive layouts with themed controls, keyboard navigation and stable widget IDs.
- Browse large datasets with virtualized tables, asynchronous filtering and charts.
- Edit multilingual text with grapheme-aware navigation, bidirectional layout and Windows IME support.
- Choose OpenGL 3.3 Core or Legacy rendering with shared clipping and text atlases.
- Integrate the compiled CMake SDK while keeping the existing tinygui.h API.

## Widget Gallery

| Themed controls | Virtualized tables |
| --- | --- |
| ![Controls on Windows](docs/phase5/gallery-controls.png) | ![Table view](docs/phase5/gallery-table.png) |
| **Charts** | **Right-to-left layout** |
| ![Chart examples](docs/phase5/gallery-charts.png) | ![Right-to-left widgets](docs/phase5/gallery-rtl.png) |

[Validation history](PHASE7.md) · [Release notes](RELEASE_NOTES.md) · [SDK guide](site/install.md) · [Framework guide](site/guide.md) · [Migration from 1.0](site/migration.md) · [Changelog](CHANGELOG.md)

## Install and run an independent consumer

The following commands assume LLVM-MinGW x64 UCRT, Ninja, Git and CMake on PATH in PowerShell. Use a separate installation prefix per build configuration.

```powershell
cmake -S . -B build/beta -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DNOVAGUI_STATIC_RUNTIME=ON -DBUILD_TESTING=ON -DNOVAGUI_TEST_GRAPHICS=ON
cmake --build build/beta --parallel 4
ctest --test-dir build/beta --output-on-failure
cmake --install build/beta --prefix C:/NovaSDK/Release
cmake -S C:/NovaSDK/Release/share/NovaGUI/consumer -B build/client -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-static -DCMAKE_PREFIX_PATH=C:/NovaSDK/Release
cmake --build build/client
./build/client/minimal.exe
```

The [minimal window](examples/consumer/minimal.cpp) and [counter](examples/consumer/counter.cpp) use [this standalone CMake project](examples/consumer/CMakeLists.txt). In your own C++20 project use the exported target.

```cmake
find_package(NovaGUI CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE NovaGUI::NovaGUI)
```

Keep `#include <tinygui.h>` and `tinygui::`. Use `<novagui/version.h>` for the full prerelease version. The [FetchContent example](examples/fetch/CMakeLists.txt) builds from local sources. [Packaging notes](packaging/README.md) describe experimental recipes and the shared-library boundary. See [third-party notices](THIRD_PARTY.md).

All 15 jobs in the [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50245190970) passed at `8991144`. Windows Server 2022 used Mesa and ran 10 MSVC and 11 LLVM-MinGW tests per configuration. Native dialogs ran on a local Windows desktop only. Ubuntu 24.04 ran nine tests each with GCC and Clang under Xvfb per configuration, plus five sanitizer tests in Debug. macOS ARM64, Intel and ARM64 shared builds passed the headless and SDK consumer checks. Each macOS job skipped four Core and Legacy graphics and widget tests because GLFW could not obtain an accelerated OpenGL pixel format. Native macOS rendering remains unverified. Clean Windows machine testing, physical Linux and MSVC desktop coverage, multi-monitor DPI, real IME and screen-reader tests remain outstanding. See [accessibility and automation](site/platform.md).

## Build the manual locally

Install Node.js 24 or newer and Doxygen. From the repository root run `npm --prefix site ci --ignore-scripts` and `npm --prefix site run build`. The output at `site/.vitepress/dist` contains the guide and generated API reference for [NovaGUI documentation](https://novagui.mustafahashim.com/) at the domain root. The build checks local links and assets, including Doxygen under `/api/`. SDKs belong on [GitHub Releases](https://github.com/iimofo/NovaGUI/releases).

### Deploy the documentation

After building, run these commands from the repository root. Sign in to the Cloudflare account with the active `mustafahashim.com` zone. Check that the exact docs hostname is free before deploying. Leave the apex, www and personal website configuration unchanged.

```sh
cd site
npx wrangler@4 login
npx wrangler@4 deploy --dry-run
npx wrangler@4 deploy
```

Only the last command publishes. The local `wrangler.toml` configures the `novagui-docs` Worker to serve only `.vitepress/dist`. Cloudflare provisions DNS and TLS for the configured custom domain. Verify `novagui.mustafahashim.com` under Workers & Pages → novagui-docs → Settings → Domains & Routes.

## Widget Gallery

Build `novagui_widget_gallery` with the default showcase option. Run with `--legacy` to select the compatibility backend or `--benchmark` for startup, full gallery and virtualized table measurements. Search for a component, use Tab and Shift+Tab to move focus, and activate buttons with Enter or Space. Arrow keys adjust values and Escape closes menus and dialogs. Try the Appearance page to customize accent, motion, radius and borders. Import and Export use `theme.json` in the working directory.

```cpp
#include "tinygui.h"

struct Preferences {
    tinygui::ui::Kit ui;
    bool sync = true;
    float volume = 0.75f;

    void draw(double seconds) {
        ui.begin(seconds);
        ui.toggle(tinygui::widgetId("sync"), {24, 24, 200, 36}, "Sync", sync);
        ui.slider(tinygui::widgetId("volume"), {24, 80, 200, 36}, volume);
    }
};
```

Keep the instance between frames. Call `draw(glfwGetTime())` between `beginFrame()` and `endFrame()`. Use stable, distinct IDs and logical rectangles from Phase 4. Assign `ui.theme = tinygui::ui::preset(tinygui::ui::Scheme::Dark)` to switch themes. See [Phase 5](PHASE5.md) for the widget catalog, benchmark results and platform limitations.

## Responsive layouts

Build `novagui_layout_showcase` with the default showcase option. Drag the divider to resize the sidebar. Drag the Deployments heading to either side or click it to switch sides. Scroll the deployment list, narrow the window, collapse Key metrics, select Latency and switch RTL on. Save and Restore use `nova-layout.txt` in the working directory. Values in the dashboard are illustrative.

```cpp
#include "tinygui.h"

tinygui::layout::Tree dashboard;
void setup() {
    using namespace tinygui::layout;
    Style row;
    row.mode = Mode::Flex;
    row.padding = all(16);
    row.gap = 12;
    dashboard.set(root, row);
    Style sidebar;
    sidebar.width = percent(25);
    sidebar.minWidth = 140;
    dashboard.add(root, sidebar);
    Style content;
    content.width = weight();
    dashboard.add(root, content);
}
```

Call `setup()` once. Each frame call `dashboard.layout({0, 0, width, height}, direction)` with logical dimensions and a `tinygui::LayoutDirection`. Keep the IDs returned by `add` and use `dashboard[id].bounds` to position controls. A `tinygui::layout::Clip` scoped to the box clips drawing and widget events. The existing cursor API is unchanged. See the [layout architecture](ARCHITECTURE.md#phase-4-responsive-layout) and [technical report](PHASE4.md).


## Build Instructions

NovaGUI's CMake build requires CMake 3.24 or later, a C++20 compiler,
a C compiler for the dependency build, and OpenGL development
headers. On Windows use an MSVC toolchain with a Windows SDK or a
MinGW-w64 toolchain with its Windows headers and import libraries. On
macOS install Xcode Command Line Tools. On Debian or Ubuntu install
`libgl1-mesa-dev` and `xorg-dev`; the pinned GLFW build defaults to X11 on Linux.
Enable the Wayland backend with `-DGLFW_BUILD_WAYLAND=ON` after installing
the Wayland development packages.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CMake downloads and verifies pinned GLFW 3.4, FreeType 2.15.0, and
HarfBuzz 12.3.2 sources. Use
`-DNOVAGUI_USE_SYSTEM_GLFW=ON` for an installed GLFW 3.4-compatible CMake
package, or `-DFETCHCONTENT_SOURCE_DIR_GLFW=/path/to/glfw-3.4` for a
previously verified local source tree. Use `-DNOVAGUI_USE_SYSTEM_FREETYPE=ON`
to link an installed FreeType 2.14 or newer.

Run `novagui_demo` from the directory containing the executable so it finds
both demo images. On a single-config build this is `build`. With the Visual
Studio generator it is typically `build/Release`. Enable the OpenGL smoke
test with `-DNOVAGUI_TEST_GRAPHICS=ON` on a machine with a usable desktop.

Applications that add this project via `add_subdirectory` link
`NovaGUI::NovaGUI` and include `tinygui.h`. Call
`tinygui::shutdown()` after the frame loop to release the window and context.

### Typography

```cpp
tinygui::label(20, 20, "Settings", tinygui::HEADING_FONT);
const tinygui::FontStyle custom{16, tinygui::FontWeight::Medium};
tinygui::alignedLabel(20, 60, 240, 32, "Centered", custom);
const auto metrics = tinygui::measureText("Centered", custom);
```

Font sizes use logical pixels. Existing float-scale labels and measurements
still work with a scale of `2.0f` corresponding to 14 logical pixels.
`tinygui::setFontFile(path)` loads a local TrueType or OpenType font and an
empty path restores automatic selection. The default uses Segoe UI Variable
or Segoe UI on Windows when installed, with a redistributable Noto Sans
fallback included under the SIL Open Font License.

Portions of this software are copyright © 1996–2026 The FreeType Project
(https://freetype.org). All rights reserved. See the
[FreeType license](licenses/FreeType.txt), [HarfBuzz license](licenses/HarfBuzz.txt),
and [Noto Sans license](assets/fonts/OFL-NotoSans.txt).

See [ARCHITECTURE.md](ARCHITECTURE.md) for the module map and findings.

### Renderer showcase

`novagui_showcase` demonstrates primitives, typography, transparency,
textures, nested clipping, and existing widgets. It starts with the Core
backend when available. Pass `--legacy` to select the compatibility backend
or `--core` to require OpenGL 3.3 Core.

```sh
novagui_showcase --benchmark
```

The benchmark prints measurements for 100, 1,000 and 10,000 widgets on both
backends. Applications can select a backend with the four-argument
`tinygui::init` overload and access timings through `tinygui::rendererStats()`.

### Unicode and input

`novagui_unicode_showcase` demonstrates multilingual rendering, selectable
paragraph direction, single-line and multiline editors, clipboard commands,
and popup and modal interaction. Use Tab and Shift+Tab to move focus.

```cpp
tinygui::InputState message;
tinygui::TextInputOptions options;
options.direction = tinygui::TextDirection::RTL;
options.maxGraphemes = 140;
tinygui::input(20, 20, 400, 36, message, "Message", options);
```

`InputState::text` stores UTF-8 in `std::string`. Pass `text.c_str()` to C
APIs. Initialization installs the GLFW input callbacks automatically.
Applications that supply their own GLFW character or key callbacks can
still forward events to `tinygui::onChar` and `tinygui::onKey`.
