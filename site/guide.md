# Framework guide

## Window and rendering

Call `tinygui::init(width, height, title)` on the main thread and check its boolean result before polling. The default tries Core and then Legacy. Pass `RendererBackend::Core` or `RendererBackend::Legacy` as a fourth argument to require one. Keep the GLFW context current and use one window. Coordinates are logical pixels. For framebuffer operations query the framebuffer size separately. Use [the complete loop](./quickstart.md) to see when to construct and destroy state.

Drawing records commands until `endFrame()`. Submit ordinary content before overlays. Avoid raw fixed-function GL on Core. Check `textureValid` before reuse, release textures on the context thread and reload after shutdown. The image cache is keyed by name. Use trusted local images and fonts.

## Widgets and design

Calls like `button` return activation for that frame. Retain values such as slider positions, selected rows, open flags and input buffers in the application. IDs must be unique and stable when labels or positions change. Use one long-lived `ui::Kit` and call `begin(glfwGetTime())` once per frame. Buttons, switches, segmented controls, number fields, pickers, navigation, notifications and menus share a theme. Use `ui::preset(ui::Scheme::Dark)` for dark surfaces. Light, System and HighContrast are also available. Validate the result of `importTheme` before saving a profile. Invalid imports leave the existing theme intact.

Retain a `ui::Motion`, call `target` on state changes and sample `value` with monotonic seconds. Honor the theme's reducedMotion setting. Submit a custom modal on every frame while open. For legacy dialogs pair `openConfirm` with `takeDialogResult` and consume each answer once.

## Layout

Build a `layout::Tree` once. Add children under `layout::root`, retain IDs and use unique nonzero keys for saved state. A new node can invalidate references. Use `set` for style, `update` for state, then `layout(viewport, direction)` and read each box by ID. Measurement propagates natural sizes up. Arrangement distributes space down. Stacks, single-line flex, equal-width grids and splits share padding and gap rules. Apply clipping to painting and hit testing. Submit nested scroll handlers inside out. Save state separately from application data. Restore after rebuilding the same topology.

## Typography, Unicode and RTL

Pass UTF-8 to labels and use `measureText` with the same font role for alignment. HarfBuzz shapes runs and FreeType rasterizes the shared glyph atlas. Noto Sans is embedded. Install suitable language fonts for full script coverage. Text direction controls paragraph ordering and layout direction controls placement. Choose RTL independently for each. Cursor offsets are UTF-8 byte positions. Prefer editing operations over slicing. Keep one `InputState` per field. Use `TextInputOptions` for language, validation, grapheme limits, masking or read-only state. Use `textArea` for wrapped multiline text.

## Input and focus

Poll once each frame. Key and character callbacks queue events. Forward replaced callbacks to `onKey` and `onChar` exactly once. Tab order uses the previous frame. Stable IDs let the router release focus when widgets disappear and keep pointer capture during drags. Modals and popups take priority over underlying content. Use explicit IDs for repeated controls.

## Data and virtualization

A `ui::Model` exposes rows, header views and a cell callback. Back every returned string view with stable storage. Increment revision on changes to rows, headers or ordering. Set identity for reconstructed views. Keep one `ui::Table` per view. Pass model and table to `kit.table` and retain widths, scroll and selection. Fixed pitch makes visible-row calculations cheap. Sorting builds an index and filtering scans cells. Selection uses source positions and resets on revision changes.

Supply a dedicated `ui::AsyncQuery` as the last table argument for expensive queries. Refresh on the UI thread. The worker calls providers on a background thread. Capture immutable snapshots, avoid UI calls, keep data alive until worker destruction and allow cancellation to finish. Exceptions propagate on refresh. Avoid blocking callbacks because destruction joins the worker.

## Charts

Maintain a `ui::Kit::ChartCursor` per chart and pass a span of finite points with `ui::Kit::Chart`. Choose line, area, bar, horizontal, scatter, sparkline, pie or donut. Keep labels and colors alive. Supply nonnegative slice values. Cartesian sampling may miss narrow peaks. Reduce large inputs before drawing if extrema matter.
