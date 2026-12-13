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

// Submit in painter order, using the same clipped rectangle as layout hit tests.
namespace layout {
struct Clip {
    explicit Clip(const Box &b) {
        auto r = b.clip;
        pushClip(r.x, r.y, r.width, r.height);
    }
    Clip(const Clip &) = delete;
    ~Clip() { popClip(); }
};
inline void panel(const Box &b, Color fill, float radius = 10) {
    Clip scope(b);
    auto r = b.bounds;
    drawRoundedRect(r.x, r.y, r.width, r.height, radius, fill);
}
inline void groupBox(const Box &b, const char *title, Color border,
                     LayoutDirection dir = LayoutDirection::LTR) {
    Clip scope(b);
    auto r = b.bounds;
    drawRoundedBorder(r.x, r.y, r.width, r.height, 10, 1, border);
    alignedLabel(r.x + 16, r.y + 8, r.width - 32, 28, title, BODY_FONT, THEME_TEXT,
                 dir == LayoutDirection::RTL ? TextAlign::Right : TextAlign::Left);
}
inline bool pressed(WidgetId id, const Box &b) {
    auto hit = detail::clippedHit(b.clip);
    if (!id || hit.width <= 0 || hit.height <= 0)
        return false;
    detail::registerWidget(id, hit);
    return detail::takePress(id, hit) || detail::activationKey(id);
}
inline void scrollPanel(Tree &tree, Id id, float step = 36) {
    auto &router = ctx.inputRouter;
    if (!router.permitted(router.layer))
        return;
    float delta = 0;
    for (auto &e : router.frame)
        if (!e.consumed && e.kind == detail::EventKind::Scroll &&
            detail::hit(detail::clippedHit(tree[id].clip), e.x, e.y)) {
            delta -= e.scrollY * step;
            e.consumed = true;
        }
    if (delta)
        tree.scroll(id, delta);
}
inline bool splitView(Tree &tree, Id id, WidgetId handle) {
    Box grip;
    grip.clip = tree[id].divider;
    auto &r = ctx.inputRouter;
    if (pressed(handle, grip) && ctx.mouseDown)
        r.capture = handle;
    if (r.capture != handle || !ctx.mouseDown)
        return false;
    tree.dragDivider(id, ctx.mouseX);
    return true;
}
inline void selectTab(Tree &tree, Id tabs, unsigned index) {
    auto st = tree.state(tabs);
    st.tab = index;
    tree.update(tabs, st);
}
inline void toggleGroup(Tree &tree, Id group) {
    auto st = tree.state(group);
    st.collapsed = !st.collapsed;
    tree.update(group, st);
}
inline void dock(Tree &tree, Id split, bool trailing) {
    auto st = tree.state(split);
    st.trailing = trailing;
    tree.update(split, st);
}
// Keep one instance per draggable title. The split's first child owns the dock.
struct DockHandle {
    bool dragging = false;
    float start = 0;
    void submit(Tree &tree, Id split, const Box &title, WidgetId id, LayoutDirection direction) {
        if (pressed(id, title)) {
            dragging = true;
            start = ctx.mouseX;
            if (ctx.mouseDown)
                ctx.inputRouter.capture = id;
        }
        if (!dragging)
            return;
        if (ctx.mouseDown) {
            dragging = ctx.inputRouter.capture == id;
            return;
        }
        dragging = false;
        if (!glfwGetWindowAttrib(ctx.window, GLFW_FOCUSED))
            return;
        auto r = tree[split].bounds;
        bool right = ctx.mouseX > r.x + r.width / 2;
        bool toggle = std::abs(ctx.mouseX - start) < 6;
        dock(tree, split,
             toggle ? !tree.state(split).trailing : right != (direction == LayoutDirection::RTL));
    }
};
} // namespace layout
