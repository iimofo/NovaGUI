# Migration and troubleshooting

## Migrating from 1.0

Keep `#include <tinygui.h>` and the `tinygui` namespace. Replace header-only compilation with a C++20 target linked to `NovaGUI::NovaGUI`. Rebuild every translation unit. The old binary interface is incompatible. Include your own image decoder explicitly if you relied on internal stb declarations.

- Replace fixed text buffers with `InputState::text` strings. Use `c_str()` for read-only C calls. After wholesale replacement reset caret and anchor to valid byte boundaries and clear both edit histories.
- Handle queued input inside the frame loop. Use `replaceSelection` for synchronous edits. Keep widget identity stable between frames.
- Check dialog results on later frames. Use explicit IDs when multiple requests can coexist.
- Allow for proportional font metrics and logical coordinates. Migrate custom fixed-function drawing to the Legacy backend or framework primitives. Finish each frame before reading results.
- Explicitly call `shutdown()`. Reload textures after restarting.

## Common failures

| Symptom | Check |
| --- | --- |
| CMake cannot find NovaGUI | Point CMAKE_PREFIX_PATH at the installed prefix. Keep the package directory and dependency archives together. |
| Windows startup error 0xC0000135 | Inspect DLL imports. Match the runtime or relink with the MinGW static flag. |
| No window | Check drivers, desktop access and context selection. Try the Legacy showcase. |
| Missing glyphs | Install script-specific fonts. The bundled face does not cover every script. |
| Wrong text or focus | Check UTF-8 encoding, callback forwarding and duplicate IDs. |
| Table appears stale | Update the model revision and ensure callback storage remains valid. |
| MCP cannot discover the app | Check both opt-ins and the Windows user session. |
