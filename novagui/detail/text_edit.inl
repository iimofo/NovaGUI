// ============== Helpers for text editing ==============
inline int textLen(InputState* input) {
    if (!input) return 0;
    return (int)std::strlen(input->text);
}

inline int clampIndex(int i, InputState* input) {
    int len = textLen(input);
    return std::max(0, std::min(i, len));
}

inline bool hasSelection(InputState* input) {
    if (!input) return false;
    return input->caret != input->selAnchor;
}

inline void resetBlink(InputState* input) {
    if (!input) return;
    input->blinkStart = glfwGetTime();
}

inline void setCaret(InputState* input, int pos, bool keepSelection) {
    if (!input) return;
    pos = clampIndex(pos, input);
    input->caret = pos;
    if (!keepSelection) input->selAnchor = pos;
    resetBlink(input);
}

inline void deleteSelectionRange(InputState* input) {
    if (!input || !hasSelection(input)) return;
    int a = std::min(input->selAnchor, input->caret);
    int b = std::max(input->selAnchor, input->caret);
    int len = textLen(input);
    std::memmove(input->text + a, input->text + b, (size_t)(len - b + 1)); // include null terminator
    input->caret = input->selAnchor = a;
    resetBlink(input);
}

// Compute per-character widths and cumulative positions
// Returns length actually processed.
inline int computeCharWidths(const char* text, float scale,
                            float* charWidths, float* cumWidths, int maxChars,
                            float* outTotalWidth) {
    const std::string_view value = text ? text : "";
    const auto len = static_cast<int>(std::min(value.size(), static_cast<std::size_t>(std::max(maxChars, 0))));
    std::array<float, TINYGUI_MAX_TEXT> localPositions{};
    std::vector<float> largePositions;
    std::span<float> positions = localPositions;
    if (len >= TINYGUI_MAX_TEXT) {
        largePositions.resize(static_cast<std::size_t>(len) + 1);
        positions = largePositions;
    }
    const auto width = detail::textCaretPositions(value.substr(0, len),
        {detail::INPUT_FONT.size * scale / TINYGUI_LABEL_SCALE, FontWeight::Regular, false}, positions);
    for (int i = 0; i < len; ++i) {
        charWidths[i] = positions[i + 1] - positions[i];
        cumWidths[i] = positions[i];
    }
    if (outTotalWidth) *outTotalWidth = width;
    return len;
}

// ==================== Character and Key handling ====================
inline void addCharToInput(unsigned int codepoint) {
    if (!ctx.activeInput) return;
    if (codepoint < 32 || codepoint > 126) return; // printable ASCII only
    if (hasSelection(ctx.activeInput)) deleteSelectionRange(ctx.activeInput);

    int len = textLen(ctx.activeInput);
    if (len >= TINYGUI_MAX_TEXT - 1) return;

    int pos = clampIndex(ctx.activeInput->caret, ctx.activeInput);
    std::memmove(ctx.activeInput->text + pos + 1, ctx.activeInput->text + pos, (size_t)(len - pos + 1)); // includes null
    ctx.activeInput->text[pos] = (char)codepoint;
    ctx.activeInput->caret = ctx.activeInput->selAnchor = pos + 1;
    resetBlink(ctx.activeInput);
}

inline void onChar(unsigned int codepoint) { addCharToInput(codepoint); }

inline void handleKey(int key, int action, int mods) {
    if (!ctx.activeInput) return;
    if (!(action == GLFW_PRESS || action == GLFW_REPEAT)) return;

    bool shift = (mods & GLFW_MOD_SHIFT) != 0;
    int len = textLen(ctx.activeInput);

    auto moveTo = [&](int pos) {
        pos = clampIndex(pos, ctx.activeInput);
        if (!shift) ctx.activeInput->selAnchor = pos;
        ctx.activeInput->caret = pos;
        resetBlink(ctx.activeInput);
    };

    switch (key) {
        case GLFW_KEY_LEFT:
            if (hasSelection(ctx.activeInput) && !shift) moveTo(std::min(ctx.activeInput->selAnchor, ctx.activeInput->caret));
            else moveTo(ctx.activeInput->caret - 1);
            break;
        case GLFW_KEY_RIGHT:
            if (hasSelection(ctx.activeInput) && !shift) moveTo(std::max(ctx.activeInput->selAnchor, ctx.activeInput->caret));
            else moveTo(ctx.activeInput->caret + 1);
            break;
        case GLFW_KEY_HOME: moveTo(0); break;
        case GLFW_KEY_END:  moveTo(len); break;
        case GLFW_KEY_BACKSPACE:
            if (hasSelection(ctx.activeInput)) {
                deleteSelectionRange(ctx.activeInput);
            } else if (ctx.activeInput->caret > 0) {
                std::memmove(ctx.activeInput->text + ctx.activeInput->caret - 1,
                             ctx.activeInput->text + ctx.activeInput->caret,
                             (size_t)(len - ctx.activeInput->caret + 1)); // includes null
                ctx.activeInput->caret--; ctx.activeInput->selAnchor = ctx.activeInput->caret;
                resetBlink(ctx.activeInput);
            }
            break;
        case GLFW_KEY_DELETE:
            if (hasSelection(ctx.activeInput)) {
                deleteSelectionRange(ctx.activeInput);
            } else if (ctx.activeInput->caret < len) {
                std::memmove(ctx.activeInput->text + ctx.activeInput->caret,
                             ctx.activeInput->text + ctx.activeInput->caret + 1,
                             (size_t)(len - ctx.activeInput->caret)); // includes null
                resetBlink(ctx.activeInput);
            }
            break;
        default: break;
    }
}

inline void onKey(int key, int /*scancode*/, int action, int mods) {
    handleKey(key, action, mods);
}
