# Your first window

Copy the installed `share/NovaGUI/consumer` directory to an empty workspace. Its CMake project builds both examples.

<<< ../examples/consumer/CMakeLists.txt{cmake}

```sh
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/NovaSDK/Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-static
cmake --build out
```

These commands target LLVM-MinGW. Omit the compiler and static linker flags for other toolchains. Run `out/minimal.exe` and press Close.

## Minimal application

<<< ./generated/minimal.cpp

Create one window on its owning thread. Poll before beginning a frame. Complete every frame before leaving the loop. Shutdown releases resources while the OpenGL context still exists. Do not reuse texture handles after restarting.

## Retained values, immediate drawing

<<< ./generated/counter.cpp

The label changes on every click. The fixed ID keeps focus stable. Keep the kit and count outside the loop so the next frame sees the updated values.
