# Platform integration

On Windows, `ui::fileDialog` supports open, save and folder selection. Handle Chosen, Cancelled, Failed and Unsupported separately. Other platforms lack equivalent native adapters. Use the GLFW owning thread for UI work.

## Accessibility

Launch the gallery with `--uia` for Windows UI Automation, `--ime` for IMM32 composition or `--inspector` for the live tree. Applications can call `access::enable(ctx.window)` and `ime::attach(ctx.window)` after successful initialization and check their return values. Shutdown detaches them. Verify actual input methods and screen readers on target hardware.

Provide public names, stable IDs and sensitive flags. A group masks descendant labels when marked sensitive before its children. Do not put private data in the group's label. Virtualized and custom drawing may be absent. The tree describes one submitted frame.

## Experimental MCP

Windows only. Both build and runtime access default to off. Configure with `-DNOVAGUI_BUILD_MCP=ON`, build the MCP server and gallery, then launch the gallery with `--mcp-readonly`. Configure a trusted local client to run `novagui-mcp.exe` over stdio. Call `list_applications` and pass the returned app ID to `get_widget_tree`. Use `inspect_widget` with an ID from that tree. Close the gallery to end access.

Only use `--mcp-interactive` with disposable data. It permits actions such as changing widget values and theme tokens. Read-only mode can still expose visible data and screenshots. Same-user processes are in the trust boundary. Sensitive nodes block frame capture. Custom pixels are not automatically detected. Keep sessions private. Requests and replies are capped at 64 KiB and 4 MiB respectively. Retry inspection after rendering another frame if a node disappeared.
