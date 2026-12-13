// ==================== Utility Functions ====================
inline void drawRect(float x, float y, float w, float h, const Color& color = COLOR_WHITE) {
    color.apply();
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

inline void drawRectOutline(float x, float y, float w, float h, const Color& color = COLOR_WHITE, float thickness = 1.0f) {
    color.apply();
    glLineWidth(thickness);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
    glLineWidth(1.0f);
}

inline void drawLine(float x1, float y1, float x2, float y2, const Color& color = COLOR_WHITE, float thickness = 1.0f) {
    color.apply();
    glLineWidth(thickness);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
    glLineWidth(1.0f);
}

namespace detail {
inline FontStyle legacyTextStyle(float scale) {
    return {BODY_FONT.size * scale / TINYGUI_LABEL_SCALE, FontWeight::Regular};
}

inline void pushClip(float x, float y, float w, float h) {
    float logicalW, logicalH;
    logicalWindowSize(logicalW, logicalH);
    int fbW, fbH;
    glfwGetFramebufferSize(ctx.window, &fbW, &fbH);
    const float sx = fbW / std::max(logicalW, 1.0f);
    const float sy = fbH / std::max(logicalH, 1.0f);
    int left = static_cast<int>(std::floor(x * sx));
    int right = static_cast<int>(std::ceil((x + w) * sx));
    int bottom = fbH - static_cast<int>(std::ceil((y + h) * sy));
    int top = fbH - static_cast<int>(std::floor(y * sy));
    if (glIsEnabled(GL_SCISSOR_TEST)) {
        GLint parent[4];
        glGetIntegerv(GL_SCISSOR_BOX, parent);
        left = std::max(left, parent[0]);
        bottom = std::max(bottom, parent[1]);
        right = std::min(right, parent[0] + parent[2]);
        top = std::min(top, parent[1] + parent[3]);
    }
    glPushAttrib(GL_SCISSOR_BIT);
    glEnable(GL_SCISSOR_TEST);
    glScissor(left, bottom, std::max(0, right - left), std::max(0, top - bottom));
}

inline void popClip() { glPopAttrib(); }
}

inline float measureTextWidth(const char* text, float scale = TINYGUI_LABEL_SCALE) {
    return text ? measureText(text, detail::legacyTextStyle(scale)).width : 0;
}

inline float measureTextHeight(const char* text, float scale = TINYGUI_LABEL_SCALE) {
    return text ? measureText(text, detail::legacyTextStyle(scale)).height : 0;
}

inline bool pointInRect(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

inline void label(float x, float y, const char* text, FontStyle style, const Color& color = THEME_TEXT) {
    if (text) detail::drawText(x, y, text, style, color.r, color.g, color.b, color.a);
}

inline void label(float x, float y, const char* text, float scale = TINYGUI_LABEL_SCALE, const Color& color = THEME_TEXT) {
    label(x, y, text, detail::legacyTextStyle(scale), color);
}

enum class TextAlign { Left, Center, Right };

inline void alignedLabel(float x, float y, float w, float h, const char* text,
    FontStyle style = BODY_FONT, const Color& color = THEME_TEXT, TextAlign alignment = TextAlign::Center) {
    if (!text) return;
    const auto metrics = measureText(text, style);
    const float spare = w - metrics.width;
    const float inset = alignment == TextAlign::Center ? spare * 0.5f
        : alignment == TextAlign::Right ? spare : 0.0f;
    label(x + inset, y + (h - metrics.height) * 0.5f, text, style, color);
}
