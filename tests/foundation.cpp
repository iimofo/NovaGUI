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
    ctx.activeInput = &inputState;
    onChar('a');
    onChar('b');
    onKey(GLFW_KEY_LEFT, 0, GLFW_PRESS, GLFW_MOD_SHIFT);
    onChar('c');
    check(std::strcmp(inputState.text, "ac") == 0 && inputState.caret == 2
        && !hasSelection(&inputState), "typing replaces the selected range");
    onKey(GLFW_KEY_HOME, 0, GLFW_PRESS, 0);
    onKey(GLFW_KEY_DELETE, 0, GLFW_PRESS, 0);
    check(std::strcmp(inputState.text, "c") == 0, "delete removes the character at the caret");
    onChar(0xe9);
    check(std::strcmp(inputState.text, "c") == 0, "legacy input accepts printable ASCII only");
    for (int i = 0; i < TINYGUI_MAX_TEXT; ++i) {
        onChar('x');
    }
    check(textLen(&inputState) == TINYGUI_MAX_TEXT - 1, "input stays within its fixed buffer");
    ctx.activeInput = nullptr;

    ctx.pendingMenuResult = 104;
    check(getMenuResult() == 104 && getMenuResult() == -1, "menu result is consumed once");
    return failures == 0 ? 0 : 1;
}
