#include "tinygui.h"

int main() {
    // Use GLFW's in-memory platform to exercise its actual API without replacing
    // formats on the user's system clipboard.
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    auto* window = glfwCreateWindow(32, 32, "Clipboard test", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    tinygui::detail::bindClipboardWindow(window);
    const std::string sample = "e\xcc\x81 \xd8\xb3\xd9\x84\xd8\xa7\xd9\x85 \xe4\xb8\xad";
    tinygui::InputState input;
    const tinygui::detail::ClipboardAccess clipboard{tinygui::setClipboardText, tinygui::clipboardText};
    const bool ok = tinygui::setClipboardText(sample)
        && tinygui::detail::clipboardEdit(input, {}, tinygui::detail::ClipboardCommand::Paste, clipboard)
        && input.text == sample && tinygui::clipboardText() == sample
        && !tinygui::setClipboardText(std::string_view("x\0y", 3));
    tinygui::detail::bindClipboardWindow(nullptr);
    glfwDestroyWindow(window);
    glfwTerminate();
    std::puts(ok ? "Unicode clipboard round trip passed through GLFW Null"
        : "Unicode clipboard round trip failed");
    return ok ? 0 : 1;
}
