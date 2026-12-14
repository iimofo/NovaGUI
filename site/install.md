# Install the SDK

Use CMake 3.24 or newer, Git, C and C++20 compilers and OpenGL development files. The Windows candidate uses LLVM-MinGW x64 UCRT and Ninja. On Linux install X11 and OpenGL headers (Debian packages `xorg-dev libgl1-mesa-dev`). On macOS install Xcode command line tools. Linux, macOS and MSVC remain pending.

## Build from a local source tree

```sh
cmake -S . -B build/sdk -G Ninja -DCMAKE_BUILD_TYPE=Release -DNOVAGUI_STATIC_RUNTIME=ON
cmake --build build/sdk --parallel 4
ctest --test-dir build/sdk --output-on-failure
cmake --install build/sdk --prefix /absolute/path/sdk
```

Use a separate prefix and build tree for Debug. On Windows use a path such as C:/NovaSDK/Release. Choose clang and clang++ from LLVM-MinGW for the C and C++ compilers. The static runtime option applies to MinGW executables. On a multi-config generator pass the configuration to build, test and install. Use matching architectures, runtimes and build types. The package installs the library and dependency archives, headers, notices and two consumer sources. A full install also includes built applications. Use the Unspecified component to install only the SDK.

The initial configure downloads pinned sources. For offline builds supply local FETCHCONTENT_SOURCE_DIR overrides for GLFW, FREETYPE, HARFBUZZ, UTF8PROC and SHEENBIDI. Optional system GLFW 3.4 and FreeType 2.14 require compatible packages at consumer configure time.

## Embed from source

Use the local FetchContent example with an unpacked NovaGUI tree. Replace the executable source path with your own.

<<< ../examples/fetch/CMakeLists.txt{cmake}

[Build the consumer](./quickstart.md)
