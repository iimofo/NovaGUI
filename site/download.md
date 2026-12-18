# NovaGUI 2.0.0-beta.2 downloads

Choose the SDK that matches your build configuration. Windows binaries use LLVM-MinGW 20251021 x64 UCRT. Keep Debug and Release in separate directories. For MSVC, Linux or macOS, [build from source](./install.md).

- [Release SDK](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/NovaGUI-2.0.0-beta.2-windows-x64-sdk-release.zip)
- [Debug SDK](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/NovaGUI-2.0.0-beta.2-windows-x64-sdk-debug.zip)
- [Demo and four showcases](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/NovaGUI-2.0.0-beta.2-windows-x64-applications.zip)
- [Experimental MCP server and opt-in gallery](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/NovaGUI-2.0.0-beta.2-windows-x64-experimental-mcp.zip)
- [Source for all platforms](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/NovaGUI-2.0.0-beta.2-source.zip)
- [SHA-256 checksums](https://github.com/iimofo/NovaGUI/releases/download/v2.0.0-beta.2/SHA256SUMS)

[Previous release and downloads (beta.1)](https://github.com/iimofo/NovaGUI/releases/tag/v2.0.0-beta.1)

## Verify before extraction

Run `Get-FileHash -Algorithm SHA256 <path-to-zip>` in PowerShell and compare the entire hash with the matching filename in SHA256SUMS. Discard a mismatched ZIP. The archives are unsigned. Checksums verify integrity, not publisher identity.

Run applications from the extracted `bin` directory with the included images. MCP is experimental and disabled by default. Only use trusted local clients and disposable data.

All 12 CTest cases passed for the beta.2 focus fix on Windows with LLVM-MinGW, including Core and Legacy graphics and accessibility checks.

For beta.1, all 15 jobs in the [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50245190970) passed at `8991144`. Windows Server 2022 used Mesa and ran 10 MSVC and 11 LLVM-MinGW tests per configuration. Native dialogs ran on a local Windows desktop only. Ubuntu 24.04 ran nine tests each with GCC and Clang under Xvfb per configuration, plus five sanitizer tests in Debug. macOS ARM64, Intel and ARM64 shared builds passed the headless and SDK consumer checks. Each macOS job skipped four Core and Legacy graphics and widget tests because GLFW could not obtain an accelerated OpenGL pixel format. Native macOS rendering remains unverified.

## Website notices

[Inter](./Inter-OFL.txt) · [VitePress](./VitePress-LICENSE.txt) · [Vue](./Vue-LICENSE.txt) · [MiniSearch](./MiniSearch-LICENSE.txt)
