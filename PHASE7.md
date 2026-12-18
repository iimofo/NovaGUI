# NovaGUI 2.0.0-beta.1 · local release candidate

**Decision: hold public release.** Work started on development/v2 at c6f4e3c. The 2.0 feature freeze remains in force. No published package, tag, site, merge or remote release is part of this checkpoint. See [release notes](RELEASE_NOTES.md) and [remaining gates](RELEASE_CHECKLIST.md).

## Beta checkpoint on 18 December 2026

All 15 jobs in the [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50241744856) passed at `d9741ac`. Windows MSVC and LLVM-MinGW used Mesa. Linux GCC and Clang used Xvfb. macOS ARM64, Intel and ARM64 shared builds passed the headless and SDK consumer checks. Each macOS job skipped four Core and Legacy graphics and widget tests because GLFW could not obtain an accelerated OpenGL pixel format. Native macOS rendering remains unverified.

| Job | CTest results per configuration |
| --- | --- |
| Windows MSVC | 10 passed |
| Windows LLVM-MinGW | 11 passed including MCP |
| Ubuntu GCC and Clang | 9 passed |
| Ubuntu sanitizers | 5 passed in Debug |
| macOS ARM64, Intel and ARM64 shared | 5 passed and 4 skipped |

Windows native dialogs require an interactive session. They passed locally with LLVM-MinGW and were excluded from hosted runs. The clipboard test uses GLFW Null. Real desktop and clean VM checks remain open.

## Historical evidence from 14 December 2026

Local host on 14 December 2026 was Windows 11 Pro x64, LLVM-MinGW 20251021 UCRT Clang 21.1.4, C++20, CMake 3.31.8, Ninja, GLFW 3.4 Win32/WGL, NVIDIA 617.42 and Node 26.13.0. The desktop tests reported Core 3.3.0, Legacy 4.6.0, Segoe UI Variable and 1.25 × 1.25 framebuffer density. Tests use the embedded Noto Sans fallback, Unicode editing and mixed-direction layout. The clipboard round trip uses the GLFW Null platform. Native clipboard and a new multi-monitor DPI sweep remain outstanding.

| Build tree | Configuration | MCP | CTest | Seconds |
| --- | --- | --- | ---: | ---: |
| sdk-debug | Debug | Off | 11/11 | 11.58 |
| sdk-release | Release | Off | 11/11 | 9.76 |
| unicode-debug | Debug | On | 12/12 | 18.84 |
| unicode-release | Release | On | 12/12 | 16.95 |
| san | Debug ASan + UBSan | On | 12/12 | 32.15 |

All five runs used the updated FreeType sources. 58 executions cover 12 distinct test cases. Cases include foundation, clipboard, graphics_core, graphics_legacy, layout, widgets, widgets_core, widgets_legacy, accessibility, dialogs, semantics and optional mcp. Raw local logs are in `build/<tree>-rc.txt` and `build/<tree>/Testing/Temporary/LastTest.log`. Rebuild instructions are in README.md. For sanitizers apply `-fsanitize=address,undefined -fno-sanitize-recover=all` to C and C++ without static runtime flags, add `-Wall -Wextra` to C++ and put the matching Clang runtime DLLs on PATH. No sanitizer reports or compiler warnings appeared in the final instrumented build and tests. HarfBuzz issues an upstream CMake maintenance warning. The instrumented tests do not establish leak or race freedom.

The historical measurements above predate the hosted SDK matrix.

## Stability and security audit

| Area | Finding and disposition |
| --- | --- |
| Ownership and startup | Single-window GLFW initialization guards duplicate creation. The gallery now has a scope guard after successful init, covering early adapter failures. Shutdown detaches adapters, frees atlas and image handles, destroys the device with a current context and resets widget and semantic state. Repeat initialization is exercised by graphics smoke. |
| GPU resources | Device teardown invalidates weakly tracked textures and deletes GL buffers, programs and queries. Draw commands retain texture references through submission. Texture updates validate extents. Do not release or use GL handles from arbitrary threads. Long-duration driver memory and context-loss testing remain open. |
| Decoder and API | An inline loader previously referenced different translation-unit-local stb implementations. One compiled decoder now supplies the same public call. Removed unused result variables, initialized warning-prone fields and retained the legacy showIcon parameter. Examples and context identity tests cover compatibility. No stable binary ABI is asserted. |
| Models and concurrency | A throwing provider previously left the new query key cached against a partial index. Cache validity now follows successful completion. A regression test retries the same query. Async jobs use mutex-protected handoff, cancellation and joining. Providers still own immutable backing data, must tolerate worker access and must not block destruction. No ThreadSanitizer result. |
| Input and lifetime | The router tracks IDs and consumes queued events by priority. Tests cover focus expiry, capture, overlays, disabled controls and modal isolation. Applications retain state, supply stable IDs and forward callbacks once. Full permutations, live IME and screen readers remain open. |
| MCP | Default build excludes MCP. The optional gallery starts disconnected. Local Windows pipes restrict access to the user SID and reject remote clients. JSON checks depth, duplicate keys, schema, sizes and supported operations. Read-only and interactive tests cover sensitive fields, capture denial, disabled nodes, modal isolation and invalid arguments. Same-user processes are trusted. Public labels, geometry, row counts and custom pixels can expose information. Use disposable data. No independent penetration or prolonged load test. |
| Dependencies | Pinned bundled FreeType moved from 2.14.3 to 2.15.0 following the [upstream security fixes](https://github.com/freetype/freetype/blob/VER-2-15-0/docs/CHANGES) including CVE-2026-95512. The 12.3.2 HarfBuzz pin is above the affected range for [CVE-2026-22693](https://nvd.nist.gov/vuln/detail/CVE-2026-22693). Local source overrides bypass CMake download verification. Verify origins before distributing. Use trusted images and fonts. See the subsequent release review in THIRD_PARTY.md. |

[Third-party notices](THIRD_PARTY.md) cover GLFW, FreeType, HarfBuzz, utf8proc, SheenBidi, Noto Sans, stb_image, optional JSON and LLVM-MinGW runtime code. The font hash matched the checked-in record. Do not redistribute system fonts. See [the distribution review](THIRD_PARTY.md) for the updated licenses and asset provenance.

## SDK and distribution

Use separate installation prefixes per configuration. See the [installation commands](README.md#install-and-run-an-independent-consumer). The CMake package exports NovaGUI::NovaGUI, OpenGL and thread requirements, private static dependency archives and GLFW headers. The numeric CMake version is 2.0.0. Check NOVAGUI_VERSION_STRING in novagui/version.h for the beta suffix. Include tinygui.h as before. The local recipes in packaging and conanfile.py are untested.

The installed consumer was copied outside the checkout to `%TEMP%/NovaGUI-rc-{Debug,Release}/source`. Both examples built using only the SDK prefix and the toolchain. The local FetchContent project also built. For both configurations the demo, renderer, Unicode, layout, gallery, minimal window and counter opened responsive windows and closed normally with a system-only PATH. Static linking avoids dependence on the developer's libc++, libunwind and winpthread DLLs. A stripped PATH is not a clean-machine test.

Windows MCP showed the installed Release gallery rendering the Controls page. A pointer click was preempted and control was released. Windows MCP then ran tests/accessibility.ps1 against the installed gallery. Focus, Space, toggle, selection, table filtering and password checks passed without taking the mouse.

Run tools/package.ps1 on a clean revision after configuring the trees described in the candidate workflow. The local destination is `build/release`. Each binary ZIP contains notices, revision and a direct-component CycloneDX inventory. Application packages include DLL import lists. The source archive excludes the historical GLFW DLL. SHA256SUMS covers every ZIP. None is signed.

## Documentation

The VitePress site lives under site with the domain root as its base, automatic light and dark appearance, original Phase 5 images, source-backed examples and a Doxygen reference. Reproduce with npm ci and the build commands in README.md. The local Doxygen binary was 1.18.0. VitePress 1.6.4 produced three npm audit findings. The lockfile now uses 2.0.0-alpha.21 for the static build only. The prerelease toolchain warrants repeat validation. The candidate workflow prepares an artifact and has no deployment step.

A clean npm install audited 107 packages with zero reported vulnerabilities. The build produced 365 API HTML files and 14 VitePress pages including the 404 page. The local checker resolved 371 page and asset references. It does not validate external URLs or every internal Doxygen anchor.

## Performance

[Raw logs](docs/phase7) include CTest, five-run gallery samples, a rebuilt Phase 5 baseline (e6d571e), a diagnostic first-frame probe and tools/measure.ps1 output. Windows x64 Release, same desktop and NVIDIA driver. The standalone static archive is 2,757,100 bytes in Release and 12,303,192 bytes in Debug, excluding the five dependency archives. No shared binary was built.

| Application | EXE bytes | Window median / p95 ms | Idle CPU % of one logical core | 3D engine % | Working set bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Minimal | 6,618,112 | 246.12 / 256.94 | 3.61 | 0.0 | 72,306,688 |
| Gallery without MCP | 7,474,176 | 245.16 / 254.90 | 9.81 | 3.8 | 86,970,368 |
| Gallery with read-only MCP | 7,763,968 | 258.47 / 285.04 | 10.08 | 3.0 | 86,781,952 |

After one warmup per app, 20 process launches were timed until a responsive titled window was observable. Median averages the two central observations. P95 is nearest rank. This includes PowerShell polling overhead and can precede first paint. Idle readings use the final launch, two seconds of settling and five samples of the busiest per-process Windows 3D engine at roughly one-second intervals. The integer counter can round small loads to zero. Variance and background activity prevent interpreting small differences as savings. The loop records and presents every frame at swap interval one even without input. Skipping work unconditionally would affect animation, IME, MCP, async completion and focus handling. No idle scheduling change was made during the freeze.

| Gallery workload | Startup through glFinish median / p95 ms | CPU ms | GPU ms | Frame ms | 1M table frame ms | Filter ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Rebuilt Phase 5 Core | 225.60 / 239.41 | 0.831 | 0.179 | 1.500 | 1.117 | 97.42 |
| Candidate Core | 294.84 / 313.21 | 0.825 | 0.178 | 1.458 | 1.167 | 95.15 |
| Candidate Legacy | 294.09 / 330.20 | 1.577 | 0.179 | 1.841 | 1.175 | 93.94 |
| Candidate Core read-only | 295.20 / 300.03 | 0.864 | 0.175 | 1.543 | 1.244 | 95.49 |

Five starts per mode, so startup p95 is the maximum. Frame metrics are medians of five means, each from 120 frames after 24 warmups with vsync off and GPU synchronization. CPU is recording plus submission. Asynchronous GPU timer results need not correspond to the same frame. The read-only benchmark has semantic collection and no client traffic. Its timed inner loop omits normal bridge pumping and snapshot publication. The regular idle test includes the full loop.

Published Phase 5 baselines were 1.441 ms Core, 1.798 ms Legacy and 1.082 ms for the million-row Core table. The rebuilt comparison shows a 2.8% faster Core gallery and a 4.5% slower table. Visible rows stayed at 17. The first synchronized frame increased by 69 ms. Five extra probe runs timestamped initialization, model creation, drawing, submission and swap. Waiting in glFinish after the first swap took about 72–94 ms. Model setup was under 1 ms. This localizes the wait but does not establish the driver or code cause. Profile on another GPU before promising startup parity.

## Open gates

See [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md) for the clean-machine run, independent platform validation, longer sanitization and accessibility work, supply-chain review, signing and owner approval. Phase 6 limitations remain in force.
