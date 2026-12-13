#include "tinygui.h"

#include <cstdio>

namespace {
bool check(bool success, const char* message) {
    if (!success) std::fprintf(stderr, "%s\n", message);
    return success;
}

void press(float x, float y) {
    tinygui::ctx.mouseX = x;
    tinygui::ctx.mouseY = y;
    tinygui::ctx.mousePressed = true;
    tinygui::ctx.mouseDown = true;
}
}

int main() {
    using namespace tinygui;
    if (!check(init(800, 600, "NovaGUI graphics smoke test"), "Window creation failed")) return 1;
    std::printf("GLFW: %s\nOpenGL: %s\n", glfwGetVersionString(),
        reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    bool ok = check(!init(800, 600, "Duplicate window"), "Duplicate initialization succeeded");
    ok &= check(loadImageFromFile("demo", "test1.jpg"), "Demo JPEG failed to load");
    ok &= check(createTestImage("checker"), "Checker texture failed");

    beginFrame();
    float logicalWidth, logicalHeight;
    detail::logicalWindowSize(logicalWidth, logicalHeight);
    int pixelWidth, pixelHeight;
    glfwGetFramebufferSize(ctx.window, &pixelWidth, &pixelHeight);
    const float densityX = pixelWidth / logicalWidth;
    const float densityY = pixelHeight / logicalHeight;
    std::printf("Font: %s; framebuffer density: %.2fx%.2f\n", fontFamily(), densityX, densityY);
    drawRect(0, 0, 200, 65, COLOR_BLACK);
    label(8, 8, "Grayscale coverage", HEADING_FONT, COLOR_WHITE);
    std::vector<unsigned char> pixels(static_cast<std::size_t>(pixelWidth) * pixelHeight * 4);
    glReadPixels(0, 0, pixelWidth, pixelHeight, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    bool fractionalCoverage = false;
    for (int y = pixelHeight - static_cast<int>(60 * densityY); y < pixelHeight; ++y) {
        for (int x = 0; x < static_cast<int>(195 * densityX); ++x) {
            const auto red = pixels[(static_cast<std::size_t>(y) * pixelWidth + x) * 4];
            fractionalCoverage |= red > 0 && red < 255;
        }
    }
    ok &= check(fractionalCoverage, "Font atlas produced no antialiased pixels");
    detail::pushClip(10, 10, 50, 50);
    GLint outerClip[4], restoredClip[4];
    glGetIntegerv(GL_SCISSOR_BOX, outerClip);
    detail::pushClip(25, 25, 50, 50);
    detail::popClip();
    glGetIntegerv(GL_SCISSOR_BOX, restoredClip);
    ok &= check(std::equal(std::begin(outerClip), std::end(outerClip), std::begin(restoredClip)),
        "Nested clipping did not restore the parent scissor");
    detail::popClip();
    press(20, 10);
    easyMenuBar();
    endFrame();
    beginFrame();
    press(20, 138);
    easyMenuBar();
    endFrame();
    ok &= check(getMenuResult() == 104, "File > Exit did not produce ID 104");

    beginFrame();
    press(25, 120);
    bool checked = false;
    ok &= check(checkbox(20, 110, 20, "Checkbox", checked) && checked, "Checkbox did not toggle");
    press(70, 160);
    float sliderValue = 0.0f;
    ok &= check(slider(20, 150, 100, 20, sliderValue) && sliderValue == 0.5f,
        "Slider did not reach its midpoint");
    progressBar(20, 180, 100, 15, sliderValue);
    label(20, 200, "Accented text: \xc3\xa9");
    image(20, 220, 64, 64, "demo");
    image(90, 220, 64, 64, "checker");
    alert("Smoke test", "Dismiss the alert");
    press(logicalWidth * 0.5f, logicalHeight * 0.5f + 65);
    endFrame();
    ok &= check(!isModalVisible(), "Alert did not dismiss");
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) std::fprintf(stderr, "OpenGL error: 0x%x\n", error);
    ok &= error == GL_NO_ERROR;

    shutdown();
    ok &= check(windowShouldClose() && ctx.imageCache.empty() && !ctx.activeInput,
        "Shutdown left stale context state");
    ok &= check(init(800, 600, "NovaGUI reinitialization"), "Reinitialization failed");
    shutdown();
    shutdown();
    return ok ? 0 : 1;
}
