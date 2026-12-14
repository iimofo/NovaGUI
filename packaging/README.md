# Local packaging experiments

Both recipes build the static library from this checkout. They need network access for the pinned CMake dependencies or equivalent local overrides. Neither recipe has been verified or submitted to a registry. Prefer the tested CMake installation.

- Conan 2 with a configured profile and C++20 compiler setting can run `conan create . -s compiler.cppstd=20 -s build_type=Release` from the repository root. Use the installed native CMake config.
- For vcpkg use a custom release-only static triplet with `set(VCPKG_BUILD_TYPE release)` and `vcpkg install novagui --overlay-ports=packaging/vcpkg --triplet=<local-triplet>` in classic mode. The port reads the enclosing checkout. Clear cached builds after source changes. It does not support combining Debug and Release in a single prefix.
- For the Unix shared candidate use `-DNOVAGUI_BUILD_SHARED=ON -DNOVAGUI_USE_SYSTEM_GLFW=ON` with shared GLFW 3.4. The compiled C++ interface requires matching compilers and runtimes. The package is experimental until the installed consumer and desktop tests pass. Windows shared builds are intentionally unavailable because of inline context ownership, Windows adapters and unqualified C++ exports.

Run `tools/package.ps1` from a clean checkout after the three Windows builds in the candidate workflow. Use a fresh output path. The script reads configured trees, so confirm their source revision and flags first. It archives committed sources, stages each application kit separately, checks imports and emits checksums. No signing, upload or publication takes place.
