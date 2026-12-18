# NovaGUI

[![Beta](https://img.shields.io/badge/release-2.0.0--beta.2-4659c5)](https://github.com/iimofo/NovaGUI/releases/tag/v2.0.0-beta.2)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599c)
[![SDK builds](https://github.com/iimofo/NovaGUI/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/iimofo/NovaGUI/actions/workflows/build.yml)
[![License](https://img.shields.io/badge/license-MIT-17835b)](LICENSE)

NovaGUI is an immediate-mode desktop GUI framework for C++20. Draw controls each frame and keep application state in your own code. NovaGUI uses GLFW for windows and input, OpenGL for rendering, and a compiled library for Unicode text and layout.

[Downloads](https://novagui.mustafahashim.com/download) · [Documentation](https://novagui.mustafahashim.com/) · [API reference](https://novagui.mustafahashim.com/api/) · [Contributing](CONTRIBUTING.md)

| Themed controls | Virtualized tables |
| --- | --- |
| ![Widget gallery with buttons, toggles and sliders](docs/phase5/gallery-controls.png) | ![Scrollable data table in the widget gallery](docs/phase5/gallery-table.png) |
| **Charts** | **Right-to-left layout** |
| ![Chart examples](docs/phase5/gallery-charts.png) | ![Widget gallery in right-to-left mode](docs/phase5/gallery-rtl.png) |

## Features

- Responsive layouts, themed widgets, keyboard navigation and stable widget IDs
- Virtualized tables with asynchronous filtering and sorting, plus interactive charts
- UTF-8 editing, grapheme navigation, bidirectional text and Windows IME support
- OpenGL 3.3 Core and OpenGL 2.1 Legacy rendering

## Install the SDK

Download the [Windows x64 SDK](https://novagui.mustafahashim.com/download) for your build configuration. The **unsigned** binaries target LLVM-MinGW 20251021 UCRT. Compare the ZIP's SHA-256 hash with [SHA256SUMS](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/SHA256SUMS) before extracting. Keep Debug and Release in separate directories.

For MSVC, Linux or macOS, [build from source](CONTRIBUTING.md#build-and-test). To try the gallery without a compiler, extract the applications ZIP and run `bin/novagui_widget_gallery.exe`.

## Create a window

Save this as `main.cpp`. The window closes when you click the button or use the window's close control.

```cpp
#include <tinygui.h>

int main() {
    if (!tinygui::init(800, 600, "Hello, NovaGUI")) return 1;
    glfwSwapInterval(1);

    while (!tinygui::windowShouldClose()) {
        tinygui::pollEvents();
        tinygui::beginFrame();
        bool close = tinygui::button(32, 48, 160, 40, "Close");
        tinygui::endFrame();
        if (close) break;
    }
    tinygui::shutdown();
}
```

Save `CMakeLists.txt` beside it. The exported target supplies the include paths, C++20 requirement and link dependencies.

```cmake
cmake_minimum_required(VERSION 3.24)
project(HelloNova LANGUAGES CXX)
find_package(NovaGUI CONFIG REQUIRED)
add_executable(hello main.cpp)
target_link_libraries(hello PRIVATE NovaGUI::NovaGUI)
```

With CMake, Ninja and LLVM-MinGW on your Windows `PATH`, point `CMAKE_PREFIX_PATH` at the extracted Release SDK directory containing `include` and `lib`.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-static -DCMAKE_PREFIX_PATH=C:/NovaSDK/Release
cmake --build build
./build/hello.exe
```

## Platform support and beta limits

| Platform | Verified coverage |
| --- | --- |
| Windows x64 | MSVC and LLVM-MinGW passed CI with Mesa. LLVM-MinGW also passed local desktop tests, including native dialogs. |
| Linux x64 | GCC and Clang passed CI under Xvfb. Physical desktop testing remains open. |
| macOS ARM64 and Intel | Builds and headless tests passed. Runners lacked accelerated OpenGL, so graphics tests were skipped. Native rendering remains unverified. |

The beta has no stable ABI. Clean-machine Windows testing, physical MSVC desktop coverage, native clipboard, multi-monitor DPI, real IME and screen-reader testing remain open. [Windows MCP](site/platform.md#experimental-mcp) is experimental, packaged separately and disabled by default. See the [release notes](RELEASE_NOTES.md) for details.

## License

NovaGUI uses the [MIT License](LICENSE). Retain the [third-party notices](THIRD_PARTY.md), including the [HarfBuzz](licenses/HarfBuzz.txt) and [Noto Sans](assets/fonts/OFL-NotoSans.txt) licenses.

Portions of this software are copyright © 1996–2026 [The FreeType Project](https://freetype.org). All rights reserved. See the [FreeType license](licenses/FreeType.txt).
