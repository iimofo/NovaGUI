# NovaGUI contributor instructions

- Keep NovaGUI independent. GLFW provides platform services, and OpenGL provides graphics. Do not add GUI framework dependencies.
- Preserve the `tinygui.h` include path, `tinygui` namespace, callable API and widget behavior unless the task explicitly changes them.
- Keep the GLFW loop and legacy OpenGL backend during Phase 1. Keep platform, rendering, input and widget changes in their corresponding modules.
- Use C++20 for CMake targets. Build the demo and run CTest after implementation changes. Run the graphics smoke test on a usable desktop for OpenGL and interaction changes.
- Record which operating systems, toolchains and tests actually ran. Update the changelog for changes users can observe.
- Work on development branches. Never push changes to `main`.
