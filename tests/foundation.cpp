#include "tinygui.h"

#include <cstdio>
#include <cstring>

tinygui::Context* contextFromAnotherTranslationUnit();

namespace {
int failures = 0;

void check(bool condition, const char* description) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", description);
        ++failures;
    }
}
}

int main(int argc, char** argv) {
    using namespace tinygui;

    check(contextFromAnotherTranslationUnit() == &ctx, "one context across translation units");
    check(pointInRect(10, 20, 0, 0, 10, 20), "hit test includes bottom-right edge");
    check(!pointInRect(11, 20, 0, 0, 10, 20), "hit test excludes outside point");
    const auto body = measureText("Typography");
    const auto twoLines = measureText("Typography\nTypography");
    check(body.baseline > 0 && body.descent > 0 && body.lineHeight == body.height,
        "font provides line and baseline metrics");
    check(twoLines.width == body.width && twoLines.height == body.height * 2,
        "multiline metrics use the maximum width and line height");
    check(measureText("Typography", HEADING_FONT).width > body.width,
        "logical size changes measured width");
    check(measureTextWidth("AV") < measureTextWidth("A") + measureTextWidth("V"),
        "letter pair includes kerning");
    std::array<float, 4> caret{};
    const auto unicodeWidth = detail::textCaretPositions("a\xc3\xa9", BODY_FONT, caret);
    check(caret[1] > 0 && caret[1] == caret[2] && caret[3] == unicodeWidth,
        "UTF-8 glyphs share one position and end at the same width as measurement");
    detail::textCaretPositions("ffi", detail::INPUT_FONT, caret);
    check(caret[0] == 0 && caret[1] > caret[0] && caret[2] > caret[1] && caret[3] > caret[2],
        "editable text retains a caret position for each ASCII character");
    check(!setFontFile("missing-font.otf"), "invalid custom font preserves the default");
    check(setFontFile("assets/fonts/NotoSans.ttf"), "custom TrueType font loads");
    check(std::string_view(fontFamily()).find("Noto Sans") != std::string_view::npos,
        "custom TrueType font overrides system discovery");
    if (argc > 1) {
        check(setFontFile(argv[1]), "custom OpenType font loads");
        check(measureText("abc").width > 0, "custom OpenType font yields advances");
    }
    check(setFontFile({}), "empty path restores automatic font selection");

    float x, y;
    beginLayout(10, 20, true, 4);
    advanceLayout(30, 40);
    layoutSpacing();
    getLayoutPos(x, y);
    check(x == 10 && y == 68, "vertical layout uses height and spacing");
    beginLayout(10, 20, false, 4);
    advanceLayout(30, 40);
    layoutSpacing(6);
    getLayoutPos(x, y);
    check(x == 50 && y == 20, "horizontal layout uses width and spacing");

    InputState inputState;
    check(replaceSelection(inputState, "ab"), "insert UTF-8 text");
    inputState.selAnchor = 1;
    check(replaceSelection(inputState, "c") && inputState.text == "ac", "replace selected text");
    inputState.caret = inputState.selAnchor = 0;
    check(eraseGrapheme(inputState, false) && inputState.text == "c", "delete following grapheme");
    check(replaceSelection(inputState, "\xc3\xa9") && inputState.text == "\xc3\xa9" "c", "insert non-ASCII text");
    check(replaceSelection(inputState, std::string(500, 'x')) && inputState.text.size() > 256,
        "legacy fixed buffer limit was removed");

    InputState combining;
    const std::string accent = "e\xcc\x81";
    check(graphemeBoundaries(accent) == std::vector<std::size_t>{0, 3}, "combining mark is in its base cluster");
    const std::string family = "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa7";
    check(graphemeBoundaries(family).size() == 2, "emoji ZWJ sequence is one cluster");
    check(graphemeBoundaries("\xf0\x9f\x87\xba\xf0\x9f\x87\xb8\xf0\x9f\x87\xa8").size() == 3,
        "paired flag and unpaired indicator boundary");
    check(graphemeBoundaries("\r\n") == std::vector<std::size_t>{0, 2}, "CRLF is one cluster");
    check(replaceSelection(combining, accent + family) && eraseGrapheme(combining, true)
        && combining.text == accent, "backspace removes complete emoji cluster");
    check(undoEdit(combining) && combining.text == accent + family
        && redoEdit(combining) && combining.text == accent, "undo and redo restore UTF-8 and selection");
    TextInputOptions limited;
    limited.maxGraphemes = 1;
    check(!replaceSelection(combining, "x", limited), "limit counts graphemes");
    limited.readOnly = true;
    check(!eraseGrapheme(combining, true, limited), "read-only protects data");
    limited.readOnly = false;
    limited.maxGraphemes = 20;
    limited.validate = [](std::string_view value) { return value.find('!') == std::string_view::npos; };
    check(!replaceSelection(combining, "!", limited) && combining.text == accent,
        "validator rejects edits atomically");
    std::string clipboard;
    const detail::ClipboardAccess testClipboard{
        [&](std::string_view value) { clipboard = value; return true; }, [&] { return clipboard; }};
    combining.selAnchor = 0;
    check(detail::clipboardEdit(combining, {}, detail::ClipboardCommand::Cut, testClipboard)
        && clipboard == accent && combining.text.empty(), "Unicode cut uses the exact selected bytes");
    check(detail::clipboardEdit(combining, {}, detail::ClipboardCommand::Paste, testClipboard)
        && combining.text == accent, "Unicode paste restores the original combining sequence");
    TextInputOptions secret;
    secret.password = true;
    combining.selAnchor = 0;
    clipboard = "unchanged";
    detail::clipboardEdit(combining, secret, detail::ClipboardCommand::Copy, testClipboard);
    check(clipboard == "unchanged", "password text is not sent to the clipboard");

    const std::string arabic = "\xd8\xb3\xd9\x84\xd8\xa7\xd9\x85";
    check(paragraphDirection(arabic) == TextDirection::RTL
        && paragraphDirection("123", TextDirection::RTL) == TextDirection::RTL
        && paragraphDirection(arabic, TextDirection::LTR) == TextDirection::LTR,
        "auto and explicit paragraph levels");
    const auto rtl = layoutText(arabic);
    check(rtl.clusters.size() == 4 && rtl.clusters.front().rtl
        && rtl.clusters.front().left > rtl.clusters.back().left, "Arabic clusters advance visually right to left");
    const auto mixed = layoutText("ABC " + arabic + " 123");
    check(!mixed.lines.empty() && mixed.lines.front().direction == TextDirection::LTR
        && std::count_if(mixed.clusters.begin(), mixed.clusters.end(),
            [](const VisualCluster& c) { return c.rtl; }) >= 4, "mixed text resolves both directional runs");
    const auto separator = layoutText(arabic + "\xe2\x80\xa8" + "English");
    check(separator.lines.size() == 2 && separator.lines[1].direction == TextDirection::RTL,
        "Unicode line separator retains the enclosing paragraph direction");
    const auto wrapped = layoutText("alpha beta gamma", BODY_FONT, measureText("alpha ").width + 0.1f);
    check(wrapped.lines.size() >= 2 && wrapped.lines.front().end == 6, "word wrapping breaks after the space");
    InputState moving;
    moving.text = arabic;
    TextInputOptions rtlOptions;
    rtlOptions.direction = TextDirection::RTL;
    auto view = detail::editView(moving, rtlOptions, 180);
    detail::visualMove(moving, view, GLFW_KEY_LEFT, false, false);
    check(moving.caret > 0 && moving.visualX < view.stops.back().x, "RTL left arrow moves to the next visual stop");
    detail::visualMove(moving, view, GLFW_KEY_LEFT, true, false);
    check(hasSelection(&moving) && !selectedText(moving).empty(), "RTL shift-left extends the logical selection");

    detail::InputRouter router;
    const Rect first{0, 0, 20, 20}, second{21, 0, 20, 20};
    const auto a = newWidgetId(), b = newWidgetId();
    router.begin(false, false);
    router.registerFocus(a, first);
    router.registerFocus(b, second);
    router.finish(false);
    router.pending.push_back({detail::EventKind::Press, 0, 0, 25, 5});
    router.begin(false, false);
    check(router.focus == b && router.pointerFocus, "click retains focus without a keyboard ring");
    router.registerFocus(a, first);
    router.registerFocus(b, second);
    router.finish(false);
    router.pending.push_back({detail::EventKind::Key, GLFW_KEY_TAB});
    router.begin(false, false);
    check(!router.pointerFocus, "Tab restores keyboard focus styling");
    check(router.focus == a && router.frame[0].consumed, "Tab enters focus order");
    router.registerFocus(a, first);
    router.registerFocus(b, second);
    router.finish(false);
    router.pending.push_back({detail::EventKind::Key, GLFW_KEY_TAB, GLFW_MOD_SHIFT});
    router.begin(false, false);
    check(router.focus == b, "Shift+Tab wraps backwards");
    router.registerFocus(a, first);
    router.finish(false);
    check(router.focus == 0, "removed widget loses focus without a borrowed pointer");

    ctx.pendingMenuResult = 104;
    check(getMenuResult() == 104 && getMenuResult() == -1, "menu result is consumed once");
    return failures == 0 ? 0 : 1;
}
