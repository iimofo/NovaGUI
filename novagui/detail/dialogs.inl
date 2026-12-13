// Modal Dialog implementations
inline void alert(const char* title, const char* message) {
    strncpy(ctx.modal.title, title, sizeof(ctx.modal.title) - 1);
    strncpy(ctx.modal.message, message, sizeof(ctx.modal.message) - 1);
    ctx.modal.type = 0; // Alert
    ctx.modal.visible = true;
    ctx.modal.result = 0;
}

inline bool confirm(const char* title, const char* message) {
    if (!ctx.modal.visible) {
        strncpy(ctx.modal.title, title, sizeof(ctx.modal.title) - 1);
        strncpy(ctx.modal.message, message, sizeof(ctx.modal.message) - 1);
        ctx.modal.type = 1; // Confirm
        ctx.modal.visible = true;
        ctx.modal.result = 0;
    }
    return ctx.modal.result == 1;
}

inline bool isModalVisible() {
    return ctx.modal.visible;
}

inline void drawModalDialog() {
    if (!ctx.modal.visible) return;
    
    float windowW, windowH;
    detail::logicalWindowSize(windowW, windowH);
    
    // Draw overlay
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    Color overlay(0.0f, 0.0f, 0.0f, 0.5f);
    drawRect(0, 0, (float)windowW, (float)windowH, overlay);
    
    // Dialog dimensions
    float dialogW = 400.0f;
    float dialogH = 200.0f;
    float dialogX = (windowW - dialogW) * 0.5f;
    float dialogY = (windowH - dialogH) * 0.5f;
    
    // Draw dialog background
    drawRect(dialogX, dialogY, dialogW, dialogH, THEME_INPUT);
    drawRectOutline(dialogX, dialogY, dialogW, dialogH, THEME_TEXT, 2.0f);
    
    // Title bar
    drawRect(dialogX, dialogY, dialogW, 30.0f, THEME_BUTTON);
    alignedLabel(dialogX + 12, dialogY, dialogW - 24, 30, ctx.modal.title, {14, FontWeight::Semibold}, THEME_TEXT, TextAlign::Left);
    
    // Message
    label(dialogX + 20, dialogY + 50, ctx.modal.message, BODY_FONT, THEME_TEXT);
    
    // Buttons
    float buttonW = 80.0f;
    float buttonH = 30.0f;
    float buttonY = dialogY + dialogH - buttonH - 20.0f;
    
    if (ctx.modal.type == 0) { // Alert
        float buttonX = dialogX + (dialogW - buttonW) * 0.5f;
        if (button(buttonX, buttonY, buttonW, buttonH, "OK")) {
            ctx.modal.visible = false;
            ctx.modal.result = 1;
        }
    } else if (ctx.modal.type == 1) { // Confirm
        float okX = dialogX + dialogW * 0.3f - buttonW * 0.5f;
        float cancelX = dialogX + dialogW * 0.7f - buttonW * 0.5f;
        
        if (button(okX, buttonY, buttonW, buttonH, "OK")) {
            ctx.modal.visible = false;
            ctx.modal.result = 1;
        }
        if (button(cancelX, buttonY, buttonW, buttonH, "Cancel")) {
            ctx.modal.visible = false;
            ctx.modal.result = 2;
        }
    }
    
    if (glfwGetKey(ctx.window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        ctx.modal.visible = false;
        ctx.modal.result = 2;
    }
    
    glDisable(GL_BLEND);
}
