#include <tinygui.h>
#include <novagui/version.h>

int main() {
    if (!tinygui::init(800, 600, "NovaGUI " NOVAGUI_VERSION_STRING)) return 1;
    glfwSwapInterval(1);
    while (!tinygui::windowShouldClose()) {
        tinygui::pollEvents();
        tinygui::beginFrame();
        bool done = tinygui::button(32, 48, 160, 40, "Close");
        tinygui::endFrame();
        if (done) break;
    }
    tinygui::shutdown();
}
