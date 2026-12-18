# Third-party notices

NovaGUI is MIT licensed. Retain LICENSE and the licenses directory when redistributing binary kits. The following inventory applies to the pinned build. System replacements require a fresh inventory.

| Component | Role | Terms and notice |
| --- | --- | --- |
| GLFW 3.4 | Windows and events | zlib/libpng, GLFW.md |
| FreeType 2.15.0 | Rasterization | FreeType Project License, FreeType.txt, FreeType-components.txt, FreeType-bdf.txt, FreeType-pcf.txt and zlib.txt for the bundled inflate subset |
| HarfBuzz 12.3.2 | Shaping | MIT-style, HarfBuzz.txt |
| utf8proc 2.11.0 | Segmentation | MIT and Unicode data terms, utf8proc.md |
| SheenBidi 3.1.0 | Bidirectional layout | Apache-2.0, SheenBidi.txt and SheenBidi-NOTICE.txt |
| Noto Sans | Embedded fallback | SIL OFL 1.1, OFL-NotoSans.txt under assets/fonts in source |
| [stb_image 2.34](https://github.com/nothings/stb/blob/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h) | Image decoding | MIT option, stb-image.txt |
| nlohmann/json 3.12.0 | Experimental Windows MCP only | MIT, nlohmann-json.txt |
| LLVM-MinGW UCRT | Windows static runtime | LLVM.txt, mingw-w64.txt, MinGW-runtime.txt and winpthreads.txt |

Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.
The SDK does not distribute system fonts, the graphics driver or Windows system libraries. Windows applications require x64 Windows with Universal CRT, OpenGL drivers and Windows platform APIs including UI Automation and IMM32. Match the compiler, runtime and configuration when linking the C++ SDK. Consumers of the LLVM-MinGW kit should link with `-static` or provide their own matching runtime DLLs.

## Images and source-only files

The two demo JPEGs are new AI-generated illustrations created for NovaGUI on 18 December 2026 using OpenAI image generation. The alpine lake and desert canyon were made from text prompts without third-party reference images. The project permits reuse under its MIT terms to the extent it holds rights. No exclusivity is claimed. See the [output ownership terms](https://openai.com/policies/terms-of-use/). The original JPEGs, obsolete screenshot and unverified legacy GLFW DLL are excluded from this release. The remaining gallery and inspector screenshots depict the project's own UI. The website mark is a project SVG. The unused source-only stb_easy_font.h retains Sean Barrett's public-domain dedication.

Noto Sans remains under the SIL OFL. Keep the original font name, copyright and license when distributing the embedded unmodified font. Website dependencies are separate from the Windows kits. The site carries Inter's OFL and notices for VitePress, Vue and MiniSearch. Retain generated API file notices.

## Inventory scope

Each ZIP includes a CycloneDX 1.5 inventory covering the native inputs and SHA-256 of every payload file except the inventory itself. Upstream archive digests identify CMake downloads. Source entries include optional build dependencies. LLVM-MinGW identifies the runtime toolchain family, including libc++, unwind support and MinGW runtime components. No system DLLs, Mesa CI files or compiler executables are shipped. The documentation toolchain is locked by site/package-lock.json. The inventory does not claim a complete transitive OS or compiler dependency graph.

## Dependency review on 18 December 2026

The OSV commit scan covered GLFW, FreeType, HarfBuzz, utf8proc, SheenBidi, nlohmann/json, stb and the LLVM-MinGW distribution scripts. A commit scan does not cover every runtime component. The site lockfile passed npm audit. Use trusted fonts and images only.

- Replaced stb_image 2.30 after reviewing [CVE-2026-5185](https://github.com/advisories/GHSA-ccf6-mw22-wphc), [5186](https://security-tracker.debian.org/tracker/CVE-2026-5186) and [5313](https://security-tracker.debian.org/tracker/CVE-2026-5313). The pinned 2.34 header incorporates upstream GIF changes. No claim is made that every malformed input is safe.
- [CVE-2026-113679](https://osv.dev/vulnerability/CVE-2026-113679) and [113680](https://osv.dev/vulnerability/CVE-2026-113680) concern the experimental HarfBuzz WASM shaper. The bundled build omits HAVE_WASM. [OSV-2026-962](https://osv.dev/vulnerability/OSV-2026-962) concerns variation optimization in the subsetter. HB_BUILD_SUBSET is off. Reassess alternate builds.
- FreeType 2.15.0 meets the [Gentoo advisory floor](https://glsa.gentoo.org/glsa/202611-16). Its internal zlib 1.3.1 subset handles inflation. The [zlib advisories](https://github.com/madler/zlib/releases) involving gzwrite and contrib/infback9 concern files outside this subset. FreeType does not call inflateGetDictionary for this path.
- Keep the complete MinGW runtime notice, including third-party exceptions and the upstream Cephes provenance caveat. The review covers shipped files and available notices. It is not a warranty of title or a legal opinion.
