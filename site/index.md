---
layout: home
hero:
  name: NovaGUI
  text: Desktop interfaces in C++20
  tagline: Own the state. Draw each frame. Build tools with GLFW, OpenGL and an independent immediate-mode widget library.
  image:
    src: /dark.png
    alt: NovaGUI Widget Gallery on Windows
  actions:
    - theme: brand
      text: Build your first window
      link: /quickstart
    - theme: alt
      text: Explore components
      link: /gallery
features:
  - title: One frame loop
    details: Use the same widgets with OpenGL 3.3 Core and the Legacy renderer.
    link: /generated/ARCHITECTURE
  - title: Multilingual text
    details: Shape UTF-8, navigate grapheme clusters and lay out mixed-direction paragraphs.
    link: /guide
  - title: Large tables
    details: Render visible rows and move sorting and filtering off the window thread.
    link: /performance
---

## 2.0.0-beta.2 · Public beta

All 12 CTest cases passed for the beta.2 focus fix on Windows with LLVM-MinGW, including Core and Legacy graphics and accessibility checks.

For beta.1, all 15 jobs in the [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50245190970) passed at `8991144`. Windows Server 2022 used Mesa and ran 10 MSVC and 11 LLVM-MinGW tests per configuration. Native dialogs ran on a local Windows desktop only. Ubuntu 24.04 ran nine tests each with GCC and Clang under Xvfb per configuration, plus five sanitizer tests in Debug. macOS ARM64, Intel and ARM64 shared builds passed the headless and SDK consumer checks. Each macOS job skipped four Core and Legacy graphics and widget tests because GLFW could not obtain an accelerated OpenGL pixel format. Native macOS rendering remains unverified. Windows archives are unsigned. Windows MCP is experimental and disabled by default. [Review distribution status](./download.md).
