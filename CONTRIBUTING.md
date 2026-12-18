# Contributing to NovaGUI

Use a development branch and open a pull request against `main`. Keep platform, rendering, input and widget changes in their respective modules. Preserve the `tinygui.h` include path, `tinygui` namespace and public behavior unless a change explicitly requires otherwise.

## Build and test

Install Git, CMake 3.24 or newer, a C compiler, a C++20 compiler and OpenGL development headers.

- **Windows** — Use MSVC with the Windows SDK or LLVM-MinGW x64 UCRT with Ninja.
- **Linux** — On Debian or Ubuntu, install `libgl1-mesa-dev` and `xorg-dev`. GLFW defaults to X11. For Wayland, install its development packages and configure with `-DGLFW_BUILD_WAYLAND=ON`.
- **macOS** — Install Xcode Command Line Tools.

From the repository root, configure and build the library, demo, showcases and tests.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/release --config Release --parallel 4
ctest --test-dir build/release -C Release --output-on-failure
```

For LLVM-MinGW, add `-G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DNOVAGUI_STATIC_RUNTIME=ON` to the configure command. Use a fresh build directory when changing compilers or configurations.

CMake fetches pinned GLFW, FreeType, HarfBuzz, utf8proc and SheenBidi sources. See the [SDK guide](site/install.md) for offline overrides and system packages.

## Desktop checks

On a usable OpenGL desktop, enable the graphics tests and rebuild. The following command runs the complete registered suite.

```sh
cmake -S . -B build/release -DNOVAGUI_TEST_GRAPHICS=ON
cmake --build build/release --config Release --parallel 4
ctest --test-dir build/release -C Release --output-on-failure
```

Use `-LE desktop` with CTest for headless testing. Windows native dialogs require an interactive session. Report skipped or excluded tests separately. For changes to graphics or interaction, exercise both Core and Legacy on a desktop.

Run `novagui_demo` from the directory containing the executable and its two JPEGs. For Ninja this is normally `build/release`. Visual Studio typically adds a `Release` subdirectory. Use `novagui_widget_gallery` to check controls and `novagui_showcase --legacy` to exercise the compatibility renderer. The layout and Unicode examples are `novagui_layout_showcase` and `novagui_unicode_showcase`.

## Test SDK installation

Install the SDK into a separate prefix for each configuration. Configure the [standalone consumer](examples/consumer) against the installed files to check that applications can find and link the package.

```sh
cmake --install build/release --config Release --component Unspecified --prefix /absolute/path/NovaSDK/Release
cmake -S /absolute/path/NovaSDK/Release/share/NovaGUI/consumer -B build/client -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/absolute/path/NovaSDK/Release
cmake --build build/client --config Release
```

Replace the example prefix with a writable absolute path. Match the SDK architecture, compiler, configuration and runtime. For LLVM-MinGW, configure the consumer with `-G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-static`. The [FetchContent example](examples/fetch) demonstrates embedding a local source tree.

## Build the documentation

Install Node.js 24 or newer and Doxygen. Run these commands from the repository root.

```sh
npm --prefix site ci --ignore-scripts
npm --prefix site run build
```

The build generates the guide and API reference in `site/.vitepress/dist` and checks local links and assets.

## Submit a change

- Describe the problem and how to reproduce or verify the change.
- List the operating systems, compilers, build configurations and tests you ran. Note any skips or limitations.
- Update the [changelog](CHANGELOG.md) for user-visible behavior changes. Include screenshots for visual changes and preserve [third-party notices](THIRD_PARTY.md).
