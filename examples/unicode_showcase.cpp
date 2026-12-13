#include "tinygui.h"

#include <cstdio>
#include <string_view>

namespace {
using namespace tinygui;
constexpr Color background{0.072f, 0.090f, 0.123f};
constexpr Color panel{0.110f, 0.135f, 0.178f};
constexpr Color border{0.25f, 0.30f, 0.39f};
constexpr Color muted{0.70f, 0.76f, 0.83f};
constexpr Color accent{0.39f, 0.91f, 0.80f};

struct Showcase {
    InputState english, arabic, mixed, paragraph, password, sample;
    std::string status = "Tab / Shift+Tab move focus. Double-click a word to select it.";
    int direction = 0;
    bool directionOpen = false;
    bool wrap = true;

    Showcase() {
        english.text = "Edit this sentence, or select a word.";
        arabic.text = "مرحبًا بالعالم، هذا نص قابل للتحرير";
        mixed.text = "Order 123 — مرحبًا بالعالم — version 2.0";
        paragraph.text = "English and العربية can share a line. Resize the content with the wrap toggle.\n"
            "The cursor moves across visible text. Shift extends the selection, including between scripts.\n"
            "Select and copy a phrase, then paste it into another field.";
        sample.text = "This sample is read-only and can be selected.";
        english.caret = english.selAnchor = english.text.size();
        arabic.caret = arabic.selAnchor = arabic.text.size();
    }
};

void card(float x, float y, float w, float h, const char* title) {
    drawRoundedRect(x, y, w, h, 12, panel);
    drawRoundedBorder(x, y, w, h, 12, 1, border);
    label(x + 16, y + 12, title, SECTION_FONT);
}

void scripts(float x, float y, float w) {
    card(x, y, w, 250, "Language samples");
    const char* names[] = {"Arabic", "Russian", "Chinese", "Japanese", "Korean"};
    const char* codes[] = {"ar", "ru", "zh", "ja", "ko"};
    const char* values[] = {"اللغة العربية", "Привет, мир!", "你好，世界", "こんにちは、世界", "안녕하세요, 세계"};
    for (int i = 0; i < 5; ++i) {
        const float rowY = y + 48 + i * 35;
        label(x + 16, rowY + 4, names[i], CAPTION_FONT, muted);
        FontStyle style{19};
        style.language = codes[i];
        alignedLabel(x + 106, rowY, w - 120, 29, values[i], style, accent,
            i == 0 ? TextAlign::Right : TextAlign::Left);
    }
}

void editors(Showcase& ui, float x, float y, float w) {
    card(x, y, w, 250, "Single-line editing");
    label(x + 16, y + 49, "English", CAPTION_FONT, muted);
    input(x + 16, y + 70, w - 32, 35, ui.english);
    label(x + 16, y + 111, "Arabic · RTL", CAPTION_FONT, muted);
    TextInputOptions rtl;
    rtl.direction = TextDirection::RTL;
    rtl.font = {18, FontWeight::Regular, false, TextDirection::RTL, "ar"};
    input(x + 16, y + 132, w - 32, 38, ui.arabic, "", rtl);
    label(x + 16, y + 177, "Mixed direction", CAPTION_FONT, muted);
    const char* directions[] = {"Auto", "LTR", "RTL"};
    dropdown(x + w - 110, y + 176, 94, 24, directions, 3, ui.direction, ui.directionOpen);
    TextInputOptions mixed;
    mixed.direction = static_cast<TextDirection>(ui.direction);
    input(x + 16, y + 207, w - 32, 30, ui.mixed, "", mixed);
}

void multiline(Showcase& ui, float x, float y, float w) {
    card(x, y, w, 280, "Multiline editing");
    checkbox(x + w - 102, y + 16, 16, "Wrap", ui.wrap);
    TextInputOptions options;
    options.wrap = ui.wrap;
    textArea(x + 16, y + 51, w - 32, 170, ui.paragraph, "Write a paragraph", options);
    label(x + 16, y + 235, "Ctrl+A select all  /  Ctrl+C copy  /  Ctrl+V paste", CAPTION_FONT, muted);
    label(x + 16, y + 252, "Ctrl+Z undo  /  Ctrl+Y redo", CAPTION_FONT, muted);
}

void options(Showcase& ui, float x, float y, float w) {
    card(x, y, w, 280, "Clipboard and input options");
    TextInputOptions readOnly;
    readOnly.readOnly = true;
    label(x + 16, y + 50, "Read-only", CAPTION_FONT, muted);
    input(x + 16, y + 70, w - 32, 35, ui.sample, "", readOnly);

    TextInputOptions password;
    password.password = true;
    password.maxGraphemes = 12;
    label(x + 16, y + 118, "Masked input · 12 grapheme limit", CAPTION_FONT, muted);
    input(x + 16, y + 139, w - 32, 35, ui.password, "Type a sample password", password);

    if (button(x + 16, y + 191, 132, 33, "Copy sample")) {
        ui.status = setClipboardText(ui.mixed.text) ? "Mixed-direction sample copied." : "Clipboard unavailable.";
    }
    if (button(x + 157, y + 191, 140, 33, "Paste to document")) {
        TextInputOptions paste;
        paste.multiline = true;
        const auto value = clipboardText();
        ui.status = !value.empty() && replaceSelection(ui.paragraph, value, paste)
            ? "Clipboard text inserted in the multiline editor." : "No plain text was available to paste.";
    }
    const auto request = widgetId("clear-document");
    if (button(x + 16, y + 234, 132, 30, "Clear document")) {
        openConfirm(request, "Clear the document?", "A confirmation blocks input to the showcase behind it.");
    }
    const auto result = takeDialogResult(request);
    if (result == DialogResult::Accepted) {
        ui.paragraph.selAnchor = 0;
        ui.paragraph.caret = ui.paragraph.text.size();
        TextInputOptions clear;
        clear.multiline = true;
        replaceSelection(ui.paragraph, {}, clear);
        ui.status = "Document cleared. Use undo in the editor to restore it.";
    } else if (result == DialogResult::Cancelled) {
        ui.status = "Clear cancelled.";
    }
}
}

int main(int argc, char** argv) {
    auto backend = tinygui::RendererBackend::Automatic;
    std::string_view sample;
    for (int i = 1; i < argc; ++i) {
        const std::string_view option = argv[i];
        if (option == "--legacy") backend = tinygui::RendererBackend::Legacy;
        else if (option == "--selection" || option == "--modal") sample = option;
        else return 2;
    }
    if (!tinygui::init(1090, 705, "NovaGUI Unicode and Input Showcase", backend)) return 1;
    glfwSwapInterval(1);
    Showcase ui;
    focusWidget(ui.english.identity.value);
    if (sample == "--selection") {
        focusWidget(ui.arabic.identity.value);
        const auto firstWord = ui.arabic.text.find(' ');
        ui.arabic.caret = firstWord == std::string::npos ? ui.arabic.text.size() : firstWord;
        ui.arabic.selAnchor = 0;
    } else if (sample == "--modal") {
        openConfirm(widgetId("clear-document"), "Clear the document?",
            "A confirmation blocks input to the showcase behind it.");
    }
    while (!windowShouldClose()) {
        pollEvents();
        if (windowShouldClose()) break;
        float w, h;
        detail::logicalWindowSize(w, h);
        beginFrame();
        drawRect(0, 0, w, h, background);
        label(24, 16, "Unicode and input", HEADING_FONT);
        label(24, 52, ui.status.c_str(), CAPTION_FONT, muted);
        const float column = (w - 66) * 0.5f;
        editors(ui, 24, 82, column);
        scripts(42 + column, 82, column);
        multiline(ui, 24, 350, column);
        options(ui, 42 + column, 350, column);
        endFrame();
    }
    shutdown();
    return 0;
}
