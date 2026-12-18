#include <tinygui.h>
#include <string>

int main() {
    if (!tinygui::init(800, 600, "Counter")) return 1;
    glfwSwapInterval(1);
    tinygui::ui::Kit kit;
    unsigned count = 0;
    while (!tinygui::windowShouldClose()) {
        tinygui::pollEvents();
        tinygui::beginFrame();
        kit.begin(glfwGetTime());
        if (kit.button(1, {40, 60, 240, 44}, "Count " + std::to_string(count)))
            ++count;
        tinygui::endFrame();
    }
    tinygui::shutdown();
}
