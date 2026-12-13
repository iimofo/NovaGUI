#pragma once

#include "typography.h"
#include <cstdint>
#include <functional>
#include <limits>

struct GLFWwindow;

namespace tinygui {
using WidgetId = std::uint64_t;
WidgetId newWidgetId();

// An assigned identity belongs to the state instance, even when its value is copied.
struct WidgetIdentity {
    WidgetId value = newWidgetId();
    WidgetIdentity() = default;
    WidgetIdentity(const WidgetIdentity&) : value(newWidgetId()) {}
    WidgetIdentity& operator=(const WidgetIdentity&) { return *this; }
};

struct TextInputOptions {
    TextDirection direction = TextDirection::Auto;
    FontStyle font = detail::INPUT_FONT;
    bool multiline = false;
    bool wrap = true;
    bool password = false;
    bool readOnly = false;
    std::size_t maxGraphemes = std::numeric_limits<std::size_t>::max();
    std::function<bool(std::string_view)> validate;
};

enum class LayoutDirection { LTR, RTL };

// Resolve one leading inset without changing the paragraph direction of its contents.
inline float leadingX(float left, float width, float inset, float itemWidth, LayoutDirection direction) {
    return direction == LayoutDirection::RTL ? left + width - inset - itemWidth : left + inset;
}

struct TextEdit {
    std::size_t offset;
    std::string before, after;
    std::size_t beforeCaret, beforeAnchor, afterCaret, afterAnchor;
};

struct InputState {
    std::string text;
    std::size_t caret = 0, selAnchor = 0;
    bool selecting = false;
    double blinkStart = 0;
    float scrollOffset = 0, scrollY = 0;
    WidgetIdentity identity;
    std::vector<TextEdit> undoHistory, redoHistory;
    std::size_t visualLine = 0;
    float visualX = 0;
    bool visualAffinity = false;
    float preferredX = -1;
};

using TextAreaState = InputState;

bool replaceSelection(InputState& state, std::string_view utf8, const TextInputOptions& options = {});
bool eraseGrapheme(InputState& state, bool backwards, const TextInputOptions& options = {});
bool undoEdit(InputState& state, const TextInputOptions& options = {});
bool redoEdit(InputState& state, const TextInputOptions& options = {});
std::string_view selectedText(const InputState& state);
bool setClipboardText(std::string_view text);
std::string clipboardText();

namespace detail {
void bindClipboardWindow(GLFWwindow* window);
enum class ClipboardCommand { Copy, Cut, Paste };
struct ClipboardAccess {
    std::function<bool(std::string_view)> write;
    std::function<std::string()> read;
};
bool clipboardEdit(InputState& state, const TextInputOptions& options, ClipboardCommand command,
    const ClipboardAccess& access);
}
}
