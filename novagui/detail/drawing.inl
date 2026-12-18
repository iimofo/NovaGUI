inline void drawRect(float x, float y, float w, float h, const Color& color = COLOR_WHITE) {
    detail::solidRect({x, y, w, h}, color);
}

inline void drawRectOutline(float x, float y, float w, float h, const Color& color = COLOR_WHITE, float thickness = 1.0f) {
    drawRoundedBorder(x, y, w, h, 0, thickness, color);
}

inline void drawLine(float x1, float y1, float x2, float y2, const Color& color = COLOR_WHITE, float thickness = 1.0f) {
    detail::strokeLine({x1, y1}, {x2, y2}, thickness, color);
}

namespace detail {
inline FontStyle legacyTextStyle(float scale) {
    return {BODY_FONT.size * scale / TINYGUI_LABEL_SCALE, FontWeight::Regular};
}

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
