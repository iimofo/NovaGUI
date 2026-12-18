# NovaGUI 2.0.0-beta.1 release gate

## Local checks

- [x] Feature freeze, local development branch, C++20 entry points and both renderers retained.
- [x] Validate opt-in MCP separately and review redaction, access bounds and clipboard behavior.
- [x] Install one SDK prefix per configuration. Build a consumer away from the repository and a FetchContent example.
- [x] Prepare desktop CI, manual artifact workflow, migration guide, generated reference and local VitePress site.
- [x] Record licensing inventory, package assembly, import scanning and checksum procedure.

## Release record and outstanding checks

The owner approved publication from `8991144` with the documented limitations. Unchecked tests remain outstanding.

- [x] Reviewed all 15 [SDK matrix](https://github.com/iimofo/NovaGUI/actions/runs/50241744856) jobs at d9741ac, including Apple Silicon, Intel and shared builds. Four desktop cases were skipped per macOS job. Windows native dialogs ran locally only.
- [ ] Confirm desktop framebuffer, native clipboard, Unicode editing and font fallback. Repeat 100–200% DPI, monitor transitions, minimized windows and both GL contexts on real desktops.
- [ ] On a clean Windows x64 VM with graphics drivers and no toolchain, verify hashes, extract applications, run tools/verify-windows.ps1 against the extracted root and exercise all screens. Repeat after moving the directory. Verify the optional package separately. Record OS and driver versions.
- [ ] Run leak detection on a supported host, prolonged resource churn, real IME composition, screen readers, client concurrency and platform-specific dialog checks.
- [ ] Resolve the first-frame timing difference and review idle utilization on representative systems.
- [ ] Confirm shared-library ABI, symbol visibility, loader paths and matching runtimes before distributing any shared kit. Validate local recipes separately.
- [x] Review native pins, advisories, replacement images, embedded font, runtime notices and inventory scope. See THIRD_PARTY.md.
- [ ] Confirm the final manifest on the clean machine and accept unsigned distribution or sign and regenerate all affected inventories and hashes.
- [ ] Review rendered guide, API links, website base path, accessibility and visual presentation. Keep downloads unpublished until real assets exist.
- [x] Obtain explicit owner approval for release scope, public distribution, version tag, branch integration, artifact publication and website deployment.

## Reproduction

Use the build commands in README.md and the candidate workflow. Keep the source revision clean. Run tools/package.ps1 with a fresh destination. Verify every SHA256SUMS entry with Get-FileHash. Keep test logs, hardware details and input data with the candidate. A failed or skipped gate must remain visible in the release decision.
