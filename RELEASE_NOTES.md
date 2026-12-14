# NovaGUI 2.0.0-beta.1 release notes

Local candidate for evaluation. No public release, published SDK, registry package or hosted site is available.

## Changes since 1.0

- Link the C++20 SDK through CMake. The public header remains `tinygui.h` and the namespace remains `tinygui`. A compiled library now owns rendering, typography, Unicode, image decoding and platform services.
- OpenGL 3.3 Core and Legacy share draw recording, logical clipping, text atlases and texture lifetime management.
- Unicode editing, bidirectional text, stable widget identity, routed input, responsive layout, themed controls, virtualized tables, async filtering, charts and the Widget Gallery are included.
- Windows adds optional UI Automation and IME composition. Local MCP tooling is experimental and requires explicit opt-in. It ships separately.
- Beta preparation fixes retry after a throwing table provider, limits stb implementation to one translation unit, and restores gallery cleanup on adapter initialization failures. The bundled FreeType pin is 2.15.0.

## Migration and limits

Recompile consumers. The library is no longer header-only. Use C++20, dynamic UTF-8 strings and byte offsets. Complete the frame, read asynchronous results and shut down on the owning thread. Keep one ABI and configuration per prefix. Do not mix MSVC and LLVM-MinGW objects. Internal stb functions are no longer transitively available. See the migration guide in the source tree under site/migration.md.

Only Windows x64 LLVM-MinGW has local beta evidence. Other platforms, shared distribution and clean-machine installation await verification. There is no ABI guarantee for the prerelease. The SDK requires an OpenGL-capable desktop. System font coverage varies. Use trusted fonts, images and local MCP clients. See PHASE6.md and PHASE7.md for the validation scope and outstanding risks.

## Candidate files

The source ZIP requires dependency downloads or local CMake source overrides. Choose the matching Debug or Release SDK. Run the demo from the applications ZIP's bin directory. The MCP ZIP contains its own bridge-enabled gallery and stdio server. Verify ZIP hashes against SHA256SUMS. The archives are unsigned. Keep LICENSE and all third-party notices with redistributions.
