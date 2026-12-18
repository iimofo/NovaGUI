# NovaGUI 2.0.0-beta.2 release notes

Beta for evaluation. See the [official guide](https://novagui.mustafahashim.com/) for installation and migration.

## Changes since beta.1

Mouse clicks keep keyboard focus without leaving a ring in light and dark themes. Keyboard navigation restores the ring. Editable fields and high-contrast controls keep visible focus.

## Changes since 1.0

- Link the C++20 SDK through CMake. The public header remains `tinygui.h` and the namespace remains `tinygui`. A compiled library now owns rendering, typography, Unicode, image decoding and platform services.
- OpenGL 3.3 Core and Legacy share draw recording, logical clipping, text atlases and texture lifetime management.
- Unicode editing, bidirectional text, stable widget identity, routed input, responsive layout, themed controls, virtualized tables, async filtering, charts and the Widget Gallery are included.
- Windows adds optional UI Automation and IME composition. Local MCP tooling is experimental and requires explicit opt-in. It ships separately.
- Beta preparation fixes retry after a throwing table provider, limits stb implementation to one translation unit, and restores gallery cleanup on adapter initialization failures. The bundled FreeType pin is 2.15.0.
- Updated the bundled image decoder to stb_image 2.34, replaced the demo JPEGs and included runtime notices and per-archive inventories.

## Migration and limits

Recompile consumers. The library is no longer header-only. Use C++20, dynamic UTF-8 strings and byte offsets. Complete the frame, read asynchronous results and shut down on the owning thread. Keep one ABI and configuration per prefix. Do not mix MSVC and LLVM-MinGW objects. Internal stb functions are no longer transitively available. See the migration guide in the source tree under site/migration.md.

All 12 CTest cases passed for the beta.2 focus fix on Windows with LLVM-MinGW, including Core and Legacy graphics and accessibility checks.

For beta.1, all 15 jobs in the [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50245190970) passed at `8991144`. Windows Server 2022 used Mesa and ran 10 MSVC and 11 LLVM-MinGW tests per configuration. Native dialogs ran on a local Windows desktop only. Ubuntu 24.04 ran nine tests each with GCC and Clang under Xvfb per configuration, plus five sanitizer tests in Debug. macOS ARM64, Intel and ARM64 shared builds passed the headless and SDK consumer checks. Each macOS job skipped four Core and Legacy graphics and widget tests because GLFW could not obtain an accelerated OpenGL pixel format. Native macOS rendering remains unverified. Shared binaries are outside this distribution. There is no ABI guarantee for the prerelease. The SDK requires an OpenGL-capable desktop. System font coverage varies. Use trusted fonts, images and local MCP clients. See PHASE6.md and PHASE7.md for the validation scope and outstanding risks.

## Downloads

The source ZIP requires dependency downloads or local CMake source overrides. Choose the matching Debug or Release LLVM-MinGW x64 UCRT SDK. Build from source for MSVC. Run the demo from the applications ZIP's bin directory. The MCP ZIP contains its own bridge-enabled gallery and stdio server. Verify ZIP hashes against SHA256SUMS. The archives are unsigned. Keep LICENSE and all third-party notices with redistributions.

## Outstanding tests

Clean Windows machine testing has not been confirmed. Physical Linux and MSVC desktop coverage, native clipboard, multi-monitor DPI transitions, real IME composition, screen readers and prolonged resource and concurrency testing remain outstanding. See the [release checklist](https://github.com/iimofo/NovaGUI/blob/899114451ef248e8c91df233bb25069f06ebe993/RELEASE_CHECKLIST.md) for details.
