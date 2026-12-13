// ==================== Layout Management ====================

// Set layout starting position and direction
inline void beginLayout(float x, float y, bool vertical = true, float spacing = 8.0f) {
    ctx.layoutX = x;
    ctx.layoutY = y;
    ctx.layoutVertical = vertical;
    ctx.layoutSpacing = spacing;
}

// Get current layout position
inline void getLayoutPos(float& x, float& y) {
    x = ctx.layoutX;
    y = ctx.layoutY;
}

// Advance layout position
inline void advanceLayout(float w, float h) {
    if (ctx.layoutVertical) {
        ctx.layoutY += h + ctx.layoutSpacing;
    } else {
        ctx.layoutX += w + ctx.layoutSpacing;
    }
}

// Layout-aware button
inline bool buttonLayout(float w, float h, const char* text) {
    bool result = button(ctx.layoutX, ctx.layoutY, w, h, text);
    advanceLayout(w, h);
    return result;
}

// Layout-aware label
inline void labelLayout(const char* text, float scale = TINYGUI_LABEL_SCALE, const Color& color = THEME_TEXT) {
    label(ctx.layoutX, ctx.layoutY, text, scale, color);
    float h = measureTextHeight(text, scale);
    advanceLayout(measureTextWidth(text, scale), h);
}

// Layout-aware input
inline bool inputLayout(float w, float h, InputState& inputState, const char* hint = "") {
    bool result = input(ctx.layoutX, ctx.layoutY, w, h, inputState, hint);
    advanceLayout(w, h);
    return result;
}

// Layout-aware checkbox
inline bool checkboxLayout(float size, const char* text, bool& checked) {
    bool result = checkbox(ctx.layoutX, ctx.layoutY, size, text, checked);
    advanceLayout(size + (text ? measureTextWidth(text) + 8 : 0), size);
    return result;
}

// Layout-aware slider
inline bool sliderLayout(float w, float h, float& value, float minValue = 0.0f, float maxValue = 1.0f) {
    bool result = slider(ctx.layoutX, ctx.layoutY, w, h, value, minValue, maxValue);
    advanceLayout(w, h);
    return result;
}

// Add spacing to layout
inline void layoutSpacing(float space = -1.0f) {
    if (space < 0) space = ctx.layoutSpacing;
    if (ctx.layoutVertical) {
        ctx.layoutY += space;
    } else {
        ctx.layoutX += space;
    }
}
