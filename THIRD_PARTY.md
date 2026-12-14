# Third-party notices

NovaGUI is MIT licensed. Retain LICENSE and the licenses directory when redistributing binary kits. The following inventory applies to the pinned build. System replacements require a fresh inventory.

| Component | Role | Terms and notice |
| --- | --- | --- |
| GLFW 3.4 | Windows and events | zlib/libpng, GLFW.md |
| FreeType 2.14.3 | Rasterization | FreeType Project License, FreeType.txt |
| HarfBuzz 12.3.2 | Shaping | MIT-style, HarfBuzz.txt |
| utf8proc 2.11.0 | Segmentation | MIT and Unicode data terms, utf8proc.md |
| SheenBidi 3.1.0 | Bidirectional layout | Apache-2.0, SheenBidi.txt and SheenBidi-NOTICE.txt |
| Noto Sans | Embedded fallback | SIL OFL 1.1, OFL-NotoSans.txt under assets/fonts in source |
| stb_image 2.30 | Image decoding | MIT option, stb-image.txt |
| nlohmann/json 3.12.0 | Experimental Windows MCP only | MIT, nlohmann-json.txt |
| LLVM-MinGW UCRT | Windows static runtime | LLVM.txt, mingw-w64.txt and winpthreads.txt |

Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.
The SDK does not distribute system fonts, the graphics driver or Windows system libraries. Windows applications require x64 Windows with Universal CRT, OpenGL drivers and Windows platform APIs including UI Automation and IMM32. Match the compiler, runtime and configuration when linking the C++ SDK. Consumers of the LLVM-MinGW kit should link with `-static` or provide their own matching runtime DLLs.

Confirm rights for original demo JPEGs and legacy source assets before public redistribution. Documentation build tools are separate from the SDK.
