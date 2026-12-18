inline WidgetId widgetId(std::string_view name, WidgetId scope = 0) {
    WidgetId hash = 14695981039346656037ull ^ scope;
    for (const unsigned char c : name) hash = (hash ^ c) * 1099511628211ull;
    return hash | (WidgetId{1} << 63);
}

inline WidgetId focusedWidget() { return ctx.inputRouter.focus; }
inline void focusWidget(WidgetId id) { ctx.inputRouter.focus = id; }

namespace detail {
inline bool showFocus(WidgetId id) {
    return focusedWidget() == id && !ctx.inputRouter.pointerFocus;
}

struct InputScope {
    InputLayer previous;
    explicit InputScope(InputLayer layer) : previous(ctx.inputRouter.layer) { ctx.inputRouter.layer = layer; }
    ~InputScope() { ctx.inputRouter.layer = previous; }
};

inline WidgetId positionId(std::string_view kind, float x, float y, WidgetId key = 0) {
    const auto a = std::bit_cast<std::uint32_t>(x);
    const auto b = std::bit_cast<std::uint32_t>(y);
    return widgetId(kind, ((static_cast<WidgetId>(a) << 32) | b) ^ key);
}

inline Rect clippedHit(Rect hit) {
    const auto clip = currentClip();
    const float x = std::max(hit.x, clip.x), y = std::max(hit.y, clip.y);
    return {x, y, std::min(hit.x + hit.width, clip.x + clip.width) - x,
        std::min(hit.y + hit.height, clip.y + clip.height) - y};
}

inline bool hit(Rect r, float x, float y) {
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

inline void registerWidget(WidgetId id, Rect rect) {
    if (id) ctx.inputRouter.registerFocus(id, clippedHit(rect));
}

inline bool widgetHovered(WidgetId id, Rect rect) {
    const auto& router = ctx.inputRouter;
    return router.permitted(router.layer, id) && (!router.capture || router.capture == id)
        && hit(clippedHit(rect), ctx.mouseX, ctx.mouseY);
}

inline bool anyPressOutside(Rect rect) {
    const auto& router = ctx.inputRouter;
    for (const auto& event : router.frame)
        if (!event.consumed && event.kind == EventKind::Press && !hit(rect, event.x, event.y)) return true;
    return router.frame.empty() && ctx.mousePressed && !router.syntheticConsumed
        && !hit(rect, ctx.mouseX, ctx.mouseY);
}

inline bool takePress(WidgetId id, Rect rect, InputEvent* result = nullptr, bool capture = false) {
    auto& router = ctx.inputRouter;
    if (!router.permitted(router.layer, id) || (router.capture && router.capture != id)) return false;
    const auto clipped = clippedHit(rect);
    for (auto& event : router.frame) {
        if (event.consumed || event.kind != EventKind::Press || (event.target && event.target != id)
            || !hit(clipped, event.x, event.y)) continue;
        event.consumed = true;
        if (id) router.focus = id;
        if (id && capture) router.capture = id;
        if (result) *result = event;
        return true;
    }
    // Retain direct pointer injection for existing applications and graphics tests.
    if (router.frame.empty() && ctx.mousePressed && !router.syntheticConsumed && hit(clipped, ctx.mouseX, ctx.mouseY)) {
        router.syntheticConsumed = true;
        router.pointerFocus = true;
        if (id) router.focus = id;
        if (id && capture) router.capture = id;
        if (result) *result = {EventKind::Press, 0, 0, ctx.mouseX, ctx.mouseY, glfwGetTime()};
        return true;
    }
    return false;
}

inline bool activationKey(WidgetId id) {
    auto& router = ctx.inputRouter;
    return router.focus == id && router.permitted(router.layer, id)
        && (router.takeKey(id, GLFW_KEY_ENTER) || router.takeKey(id, GLFW_KEY_SPACE));
}

inline bool overlayKey(int key) {
    auto& router = ctx.inputRouter;
    if (!router.permitted(router.layer)) return false;
    for (auto& event : router.frame) {
        if (!event.consumed && event.kind == EventKind::Key && event.value == key) {
            event.consumed = true;
            return true;
        }
    }
    return false;
}
}

inline int textLen(InputState* state) { return state ? static_cast<int>(state->text.size()) : 0; }

inline int clampIndex(int i, InputState* state) {
    if (!state) return 0;
    const auto boundaries = graphemeBoundaries(state->text);
    const auto next = std::upper_bound(boundaries.begin(), boundaries.end(), static_cast<std::size_t>(std::max(0, i)));
    return static_cast<int>(*std::prev(next));
}

inline bool hasSelection(InputState* state) { return state && state->caret != state->selAnchor; }
inline void resetBlink(InputState* state) { if (state) state->blinkStart = glfwGetTime(); }

inline void setCaret(InputState* state, int pos, bool keepSelection) {
    if (!state) return;
    state->caret = clampIndex(pos, state);
    if (!keepSelection) state->selAnchor = state->caret;
    state->visualAffinity = false;
    state->preferredX = -1;
    resetBlink(state);
}

inline void deleteSelectionRange(InputState* state) {
    if (state) replaceSelection(*state, {});
}

inline int computeCharWidths(const char* text, float scale, float* charWidths,
    float* cumWidths, int maxChars, float* outTotalWidth) {
    const std::string_view value = text ? text : "";
    const auto len = std::min(value.size(), static_cast<std::size_t>(std::max(maxChars, 0)));
    std::vector<float> positions(len + 1);
    const auto width = detail::textCaretPositions(value.substr(0, len),
        {BODY_FONT.size * scale / TINYGUI_LABEL_SCALE, FontWeight::Regular, false}, positions);
    for (std::size_t i = 0; i < len; ++i) {
        charWidths[i] = positions[i + 1] - positions[i];
        cumWidths[i] = positions[i];
    }
    if (outTotalWidth) *outTotalWidth = width;
    return static_cast<int>(len);
}

inline void onChar(unsigned int codepoint) {
    if (codepoint <= 0x10ffff)
        ctx.inputRouter.pending.push_back({detail::EventKind::Text, static_cast<int>(codepoint)});
}
inline void addCharToInput(unsigned int codepoint) { onChar(codepoint); }

inline void onKey(int key, int, int action, int mods) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT)
        ctx.inputRouter.pending.push_back({detail::EventKind::Key, key, mods});
}
inline void handleKey(int key, int action, int mods) { onKey(key, 0, action, mods); }
