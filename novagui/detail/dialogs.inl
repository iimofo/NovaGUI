enum class DialogResult { Pending, Accepted, Cancelled };

inline bool openConfirm(WidgetId request, const char* title, const char* message) {
    if (!request || ctx.customModal || ctx.modal.visible) return false;
    ctx.dialogResults.erase(request);
    ctx.modal.title = title ? title : "";
    ctx.modal.message = message ? message : "";
    ctx.modal.request = request;
    ctx.modal.type = 1;
    ctx.modal.result = 0;
    ctx.modal.visible = true;
    ctx.activeMenu = -1;
    ctx.inputRouter.modalOpened();
    return true;
}

inline DialogResult takeDialogResult(WidgetId request) {
    const auto result = ctx.dialogResults.find(request);
    if (result == ctx.dialogResults.end()) return DialogResult::Pending;
    const auto value = static_cast<DialogResult>(result->second);
    ctx.dialogResults.erase(result);
    return value;
}

inline void alert(const char* title, const char* message) {
    if (ctx.modal.visible || ctx.customModal) return;
    ctx.modal.title = title ? title : "";
    ctx.modal.message = message ? message : "";
    ctx.modal.request = 0;
    ctx.modal.type = 0;
    ctx.modal.result = 0;
    ctx.modal.visible = true;
    ctx.activeMenu = -1;
    ctx.inputRouter.modalOpened();
}

// Compatibility poll for callers that invoke confirm repeatedly with the same question.
inline bool confirm(const char* title, const char* message) {
    const auto request = widgetId(message ? message : "", widgetId(title ? title : ""));
    const auto result = takeDialogResult(request);
    if (result != DialogResult::Pending) return result == DialogResult::Accepted;
    openConfirm(request, title, message);
    return false;
}

inline bool isModalVisible() { return ctx.modal.visible || ctx.customModal; }

inline void drawModalDialog() {
    if (!ctx.modal.visible) return;
    detail::InputScope inputScope(detail::InputLayer::Modal);
    float windowWidth, windowHeight;
    detail::logicalWindowSize(windowWidth, windowHeight);
    drawRect(0, 0, windowWidth, windowHeight, {0, 0, 0, 0.5f});

    constexpr float width = 420, height = 200, buttonW = 80, buttonH = 32;
    const float x = (windowWidth - width) * 0.5f, y = (windowHeight - height) * 0.5f;
    const auto panel = widgetId("modalWindow", 1);
    sem::expose(panel,{x,y,width,height},"dialog",ctx.modal.title,sem::None);
    sem::Group modalGroup(panel);
    drawRect(x, y, width, height, THEME_INPUT);
    drawRectOutline(x, y, width, height, THEME_TEXT);
    drawRect(x, y, width, 32, THEME_BUTTON);
    alignedLabel(x + 12, y, width - 24, 32, ctx.modal.title.c_str(), {14, FontWeight::Semibold},
        THEME_TEXT, TextAlign::Left);
    detail::drawText(x + 20, y + 50, ctx.modal.message, BODY_FONT, 1, 1, 1, 1, width - 40, width - 40);

    const bool hasCancel = ctx.modal.type == 1;
    const auto ok = widgetId("dialog.accept", ctx.modal.request);
    const auto cancel = widgetId("dialog.cancel", ctx.modal.request);
    if (!focusedWidget()) focusWidget(ok);
    const float buttonY = y + height - buttonH - 18;
    const float okX = x + width * (hasCancel ? 0.3f : 0.5f) - buttonW * 0.5f;
    const bool accepted = button(okX, buttonY, buttonW, buttonH, "OK", ok);
    const bool cancelled = (hasCancel && button(x + width * 0.7f - buttonW * 0.5f, buttonY, buttonW, buttonH,
        "Cancel", cancel)) || detail::overlayKey(GLFW_KEY_ESCAPE);
    if (accepted || cancelled) {
        ctx.modal.visible = false;
        ctx.modal.result = accepted ? 1 : 2;
        if (ctx.modal.request) ctx.dialogResults[ctx.modal.request] = ctx.modal.result;
        ctx.inputRouter.modalClosed();
    }
}
