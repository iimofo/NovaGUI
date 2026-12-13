namespace detail {
struct CaretStop {
    std::size_t byte, line;
    float x;
};

struct EditView {
    std::string display;
    std::vector<std::size_t> realBoundaries;
    std::vector<std::size_t> displayBoundaries;
    TextLayout layout;
    std::vector<CaretStop> stops;
    FontStyle style = INPUT_FONT;

    std::size_t realByte(std::size_t visibleByte) const {
        if (displayBoundaries.empty()) return visibleByte;
        const auto next = std::upper_bound(displayBoundaries.begin(), displayBoundaries.end(), visibleByte);
        return realBoundaries[static_cast<std::size_t>(next - displayBoundaries.begin() - 1)];
    }
};

inline EditView editView(const InputState& state, const TextInputOptions& options, float width) {
    EditView view;
    view.style = options.font;
    view.style.direction = options.direction;
    if (options.password) {
        view.style.direction = paragraphDirection(state.text, options.direction);
        view.realBoundaries = graphemeBoundaries(state.text);
        view.displayBoundaries.push_back(0);
        for (std::size_t i = 1; i < view.realBoundaries.size(); ++i) {
            const auto at = view.realBoundaries[i - 1];
            const auto cp = decode(state.text, at).value;
            if (options.multiline && (paragraphSeparator(cp) || cp == 0x2028))
                view.display.append(state.text, at, view.realBoundaries[i] - at);
            else view.display += "\xe2\x80\xa2";
            view.displayBoundaries.push_back(view.display.size());
        }
    } else {
        view.display = state.text;
    }

    view.layout = layoutText(view.display, view.style, options.multiline && options.wrap ? width : 0,
        std::max(0.0f, width - 2));
    std::vector<bool> hasStops(view.layout.lines.size());
    for (const auto& cluster : view.layout.clusters) {
        view.stops.push_back({view.realByte(cluster.rtl ? cluster.end : cluster.start), cluster.line, cluster.left});
        view.stops.push_back({view.realByte(cluster.rtl ? cluster.start : cluster.end), cluster.line, cluster.right});
        hasStops[cluster.line] = true;
    }
    for (std::size_t i = 0; i < view.layout.lines.size(); ++i) {
        const auto& line = view.layout.lines[i];
        if (!hasStops[i]) view.stops.push_back({view.realByte(line.start), i, line.offset});
    }
    if (view.stops.empty()) view.stops.push_back({0, 0, 0});
    std::stable_sort(view.stops.begin(), view.stops.end(), [](const auto& a, const auto& b) {
        return a.line < b.line || (a.line == b.line && a.x < b.x);
    });
    view.stops.erase(std::unique(view.stops.begin(), view.stops.end(), [](const auto& a, const auto& b) {
        return a.byte == b.byte && a.line == b.line && a.x == b.x;
    }), view.stops.end());
    return view;
}

inline std::size_t caretIndex(const EditView& view, std::size_t byte, bool affinity = false,
    std::size_t line = 0, float x = 0) {
    std::size_t best = 0;
    float distance = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < view.stops.size(); ++i) {
        const auto& stop = view.stops[i];
        if (stop.byte != byte) continue;
        const float candidate = affinity
            ? std::abs(static_cast<float>(stop.line) - static_cast<float>(line)) * 100000
                + std::abs(stop.x - x) : 0;
        if (candidate < distance) { best = i; distance = candidate; }
    }
    return best;
}

inline std::size_t caretIndex(const EditView& view, const InputState& state) {
    return caretIndex(view, state.caret, state.visualAffinity, state.visualLine, state.visualX);
}

inline CaretStop nearestStop(const EditView& view, std::size_t line, float x) {
    auto best = view.stops.front();
    float distance = std::numeric_limits<float>::max();
    for (const auto& stop : view.stops) {
        if (stop.line != line) continue;
        if (std::abs(stop.x - x) < distance) {
            best = stop;
            distance = std::abs(stop.x - x);
        }
    }
    return best;
}

inline void moveCaret(InputState& state, CaretStop stop, bool extend) {
    state.caret = stop.byte;
    state.visualLine = stop.line;
    state.visualX = stop.x;
    state.visualAffinity = true;
    if (!extend) state.selAnchor = stop.byte;
    resetBlink(&state);
}

inline void selectWord(InputState& state, std::size_t byte) {
    const auto boundaries = graphemeBoundaries(state.text);
    if (boundaries.size() < 2) return;
    auto begin = std::upper_bound(boundaries.begin(), boundaries.end(), byte) - 1;
    if (begin == boundaries.end() - 1) --begin;
    auto end = begin + 1;
    const auto kind = wordClass(decode(state.text, *begin).value);
    if (kind != 2) {
        while (begin != boundaries.begin() && wordClass(decode(state.text, *(begin - 1)).value) == kind) --begin;
        while (end != boundaries.end() - 1 && wordClass(decode(state.text, *end).value) == kind) ++end;
    }
    state.selAnchor = *begin;
    state.caret = *end;
    state.visualAffinity = false;
    resetBlink(&state);
}

inline void visualMove(InputState& state, const EditView& view, int key, bool shift, bool command) {
    const auto i = caretIndex(view, state);
    const auto& current = view.stops[i];
    const bool rtl = !view.layout.lines.empty() && view.layout.lines[current.line].direction == TextDirection::RTL;
    if (key == GLFW_KEY_UP || key == GLFW_KEY_DOWN) {
        if (state.preferredX < 0) state.preferredX = current.x;
        const auto nextLine = key == GLFW_KEY_UP ? (current.line ? current.line - 1 : 0)
            : std::min(current.line + 1, view.stops.back().line);
        moveCaret(state, nearestStop(view, nextLine, state.preferredX), shift);
        return;
    }
    state.preferredX = -1;
    if (key == GLFW_KEY_HOME || key == GLFW_KEY_END) {
        if (command) {
            state.caret = key == GLFW_KEY_HOME ? 0 : state.text.size();
            state.visualAffinity = false;
            if (!shift) state.selAnchor = state.caret;
            resetBlink(&state);
        } else {
            const bool leading = key == GLFW_KEY_HOME;
            moveCaret(state, nearestStop(view, current.line, (leading == rtl) ? 1e8f : -1e8f), shift);
        }
        return;
    }
    const bool right = key == GLFW_KEY_RIGHT;
    if (!shift && state.caret != state.selAnchor) {
        const auto at = caretIndex(view, state.selAnchor);
        moveCaret(state, view.stops[right ? std::max(i, at) : std::min(i, at)], false);
        return;
    }
    auto next = i;
    const auto step = [&] { return right ? std::min(next + 1, view.stops.size() - 1) : next ? next - 1 : 0; };
    do {
        const auto previous = next;
        next = step();
        if (previous == next || view.stops[next].line != current.line || view.stops[next].x != current.x) break;
    } while (true);
    if (rtl && (next == i || view.stops[next].line != current.line)) {
        if (right && current.line > 0)
            moveCaret(state, nearestStop(view, current.line - 1, -1e8f), shift);
        if (!right && current.line < view.stops.back().line)
            moveCaret(state, nearestStop(view, current.line + 1, 1e8f), shift);
        return;
    }
    if (command && !state.text.empty()) {
        while (next > 0 && next + 1 < view.stops.size()) {
            const auto at = view.stops[next].byte;
            if (at == 0 || at >= state.text.size()) break;
            const auto clusters = graphemeBoundaries(state.text);
            const auto cut = std::lower_bound(clusters.begin(), clusters.end(), at);
            if (cut == clusters.begin() || cut == clusters.end()
                || wordClass(decode(state.text, *(cut - 1)).value) != wordClass(decode(state.text, at).value)) break;
            next = step();
        }
    }
    moveCaret(state, view.stops[next], shift);
}

inline bool editEvent(InputState& state, const TextInputOptions& options, InputEvent event, const EditView& view) {
    if (event.kind == EventKind::Text) {
        return replaceSelection(state, encode(static_cast<unsigned>(event.value)), options);
    }
    const bool shift = (event.modifiers & GLFW_MOD_SHIFT) != 0;
    const bool command = (event.modifiers & (GLFW_MOD_CONTROL | GLFW_MOD_SUPER)) != 0;
    const auto key = event.value;
    if (command) {
        if (key == GLFW_KEY_A) {
            state.selAnchor = 0;
            state.caret = state.text.size();
            state.visualAffinity = false;
            return false;
        }
        if (key == GLFW_KEY_C || key == GLFW_KEY_X || key == GLFW_KEY_V) {
            const auto operation = key == GLFW_KEY_C ? ClipboardCommand::Copy
                : key == GLFW_KEY_X ? ClipboardCommand::Cut : ClipboardCommand::Paste;
            static const ClipboardAccess system{setClipboardText, clipboardText};
            return clipboardEdit(state, options, operation, system);
        }
        if (key == GLFW_KEY_Z) return shift ? redoEdit(state, options) : undoEdit(state, options);
        if (key == GLFW_KEY_Y) return redoEdit(state, options);
    }
    if (key == GLFW_KEY_BACKSPACE || key == GLFW_KEY_DELETE) return eraseGrapheme(state, key == GLFW_KEY_BACKSPACE, options);
    if (key == GLFW_KEY_ENTER && options.multiline) return replaceSelection(state, "\n", options);
    if (key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT || key == GLFW_KEY_UP || key == GLFW_KEY_DOWN
        || key == GLFW_KEY_HOME || key == GLFW_KEY_END) visualMove(state, view, key, shift, command);
    return false;
}
}

inline bool styledInput(float x, float y, float w, float h, InputState& state, const char* hint,
    const TextInputOptions& options, const ui::Theme* palette, bool mirror) {
    auto& router = ctx.inputRouter;
    const auto id = state.identity.value;
    const Rect bounds{x, y, w, h};
    detail::registerWidget(id, bounds);
    const bool secret = options.password || options.sensitive;
    sem::expose(id, bounds, options.password ? "password" : "edit", hint && *hint ? hint : "Text",
        sem::Focus | (options.readOnly ? 0u : sem::Set | sem::Type), false, false, state.text, secret);
    if (sem::take(id, sem::Set) || sem::take(id, sem::Type)) {
        auto& request = sem::session.request;
        auto oldCaret = state.caret, oldAnchor = state.selAnchor;
        if (request.action == sem::Set) { state.selAnchor = 0; state.caret = state.text.size(); }
        if (!replaceSelection(state, request.text, options)) {
            state.caret = oldCaret;
            state.selAnchor = oldAnchor;
            request.consumed = false;
        }
    }
    const float width = std::max(1.0f, w - 16), height = std::max(1.0f, h - 8);
    const auto boundaries = graphemeBoundaries(state.text);
    const auto snap = [&](std::size_t byte) {
        return *std::prev(std::upper_bound(boundaries.begin(), boundaries.end(), byte));
    };
    state.caret = snap(state.caret);
    state.selAnchor = snap(state.selAnchor);
    auto view = detail::editView(state, options, width);
    const float lineHeight = std::max(1.0f, view.layout.metrics.lineHeight);
    const float top = options.multiline ? y + 4 : y + (h - lineHeight) * 0.5f;
    auto inset = [&] {
        return mirror ? std::max(0.f, width - 2 - view.layout.metrics.width) : 0.f;
    };
    const auto fromMouse = [&](float px, float py) {
        const float ly = std::clamp(std::floor((py - top + state.scrollY) / lineHeight), 0.0f,
            static_cast<float>(view.stops.back().line));
        return detail::nearestStop(view, static_cast<std::size_t>(ly), px - x - 8 - inset() + state.scrollOffset);
    };

    detail::InputEvent press{};
    bool caretMoved = false;
    if (detail::takePress(id, bounds, &press, true)) {
        const auto stop = fromMouse(press.x, press.y);
        const bool twice = router.lastClick == id && press.when - router.lastClickTime <= 0.45
            && std::hypot(press.x - router.lastClickX, press.y - router.lastClickY) < 5;
        detail::moveCaret(state, stop, (press.modifiers & GLFW_MOD_SHIFT) != 0);
        if (twice) detail::selectWord(state, stop.byte);
        state.selecting = !twice;
        router.lastClick = twice ? 0 : id;
        router.lastClickTime = press.when;
        router.lastClickX = press.x;
        router.lastClickY = press.y;
        caretMoved = true;
    } else if (router.capture == id && ctx.mouseDown && state.selecting) {
        detail::moveCaret(state, fromMouse(ctx.mouseX, ctx.mouseY), true);
        caretMoved = true;
    } else if (!ctx.mouseDown || router.capture != id) {
        state.selecting = false;
    }

    const bool active = router.focus == id && router.permitted(router.layer, id);
    if (active) {
        for (auto& event : router.frame) {
            if (event.consumed || event.target != id
                || (event.kind != detail::EventKind::Key && event.kind != detail::EventKind::Text)) continue;
            event.consumed = true;
            caretMoved = true;
            if (detail::editEvent(state, options, event, view)) {
                view = detail::editView(state, options, width);
                resetBlink(&state);
            }
        }
    }
    const auto caret = view.stops[detail::caretIndex(view, state)];
    if (active && caretMoved) {
        if (caret.x < state.scrollOffset) state.scrollOffset = caret.x;
        if (caret.x > state.scrollOffset + width - 2) state.scrollOffset = caret.x - width + 2;
        const float cy = caret.line * lineHeight;
        if (cy < state.scrollY) state.scrollY = cy;
        if (cy + lineHeight > state.scrollY + height) state.scrollY = cy + lineHeight - height;
    }
    if (router.permitted(router.layer, id)) {
        for (auto& event : router.frame) {
            if (event.consumed || event.kind != detail::EventKind::Scroll || event.target != id) continue;
            event.consumed = true;
            const bool horizontal = !options.multiline || (event.modifiers & GLFW_MOD_SHIFT) != 0;
            state.scrollOffset -= (event.scrollX + (horizontal ? event.scrollY : 0)) * 24;
            if (!horizontal) state.scrollY -= event.scrollY * lineHeight * 3;
        }
    }
    state.scrollOffset = std::clamp(state.scrollOffset, 0.0f,
        std::max(0.0f, view.layout.metrics.width - width + 2));
    state.scrollY = options.multiline ? std::clamp(state.scrollY, 0.0f,
        std::max(0.0f, view.layout.metrics.height - height)) : 0;

    const Color ink = palette ? palette->ink : THEME_TEXT;
    const Color hintColor = palette ? palette->muted : THEME_TEXT_DIM;
    if (!palette) drawRect(x, y, w, h, active ? THEME_INPUT_ACTIVE : THEME_INPUT);
    pushClip(x + 8, y + 2, width, h - 4);
    const float textX = x + 8 + inset() - state.scrollOffset, textY = top - state.scrollY;
    if (active && hasSelection(&state)) {
        const auto start = std::min(state.caret, state.selAnchor), end = std::max(state.caret, state.selAnchor);
        for (const auto& cluster : view.layout.clusters) {
            if (view.realByte(cluster.start) < end && view.realByte(cluster.end) > start)
                drawRect(textX + cluster.left, textY + cluster.line * lineHeight,
                    cluster.right - cluster.left, lineHeight, palette ? ui::fade(palette->accent, 0.3f) : THEME_SELECTION);
        }
    }
    if (!view.display.empty()) {
        detail::drawText(textX, textY, view.display, view.style, ink.r, ink.g, ink.b, ink.a,
            options.multiline && options.wrap ? width : 0, std::max(0.0f, width - 2));
    } else if (hint && *hint) {
        detail::drawText(mirror ? x + 8 + std::max(0.f, width - measureText(hint, view.style).width) : textX, textY, hint, view.style, hintColor.r, hintColor.g,
            hintColor.b, hintColor.a, 0, std::max(0.0f, width - 2));
    }
    if (active) {
        const float px = textX + caret.x, py = textY + caret.line * lineHeight;
        auto preedit = ime::anchor(id, int(px * ctx.windowScaleX), int(py * ctx.windowScaleY),
            int(lineHeight * ctx.windowScaleY), secret);
        if (!preedit.empty()) {
            float extent = measureText(preedit, view.style).width;
            drawRect(px, py, extent, lineHeight, palette ? palette->control : THEME_INPUT_ACTIVE);
            detail::drawText(px, py, preedit, view.style, ink.r, ink.g, ink.b, ink.a, 0, extent);
            drawLine(px, py + lineHeight - 1, px + extent, py + lineHeight - 1, ink);
        }
    }
    if (active && std::fmod(glfwGetTime() - state.blinkStart, 1.0) < 0.5) {
        const float cy = textY + caret.line * lineHeight;
        drawLine(textX + caret.x, cy + 1, textX + caret.x, cy + lineHeight - 1, ink);
    }
    popClip();
    if (!palette) drawRectOutline(x, y, w, h, active ? THEME_TEXT : THEME_TEXT_DIM);
    return active;
}

inline bool input(float x, float y, float w, float h, InputState& state, const char* hint,
    const TextInputOptions& options) {
    return styledInput(x, y, w, h, state, hint, options, nullptr, false);
}

inline bool input(float x, float y, float w, float h, InputState& state, const char* hint = "") {
    return input(x, y, w, h, state, hint, {});
}

inline bool textArea(float x, float y, float w, float h, TextAreaState& state,
    const char* hint = "", TextInputOptions options = {}) {
    options.multiline = true;
    return input(x, y, w, h, state, hint, options);
}
