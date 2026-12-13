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

int main(int argc, char** argv) {
    using namespace tinygui;
    const auto backend = argc > 1 && std::string_view(argv[1]) == "--legacy"
        ? RendererBackend::Legacy : RendererBackend::Core;
    if (!check(init(800, 600, "NovaGUI graphics smoke test", backend), "Window creation failed")) return 1;
    std::printf("GLFW: %s\nOpenGL: %s\n", glfwGetVersionString(),
        reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    bool ok = check(!init(800, 600, "Duplicate window"), "Duplicate initialization succeeded");
    ok &= check(rendererBackend() == backend, "Wrong renderer selected");
    if (backend == RendererBackend::Core) {
        ok &= check(glfwGetWindowAttrib(ctx.window, GLFW_OPENGL_PROFILE) == GLFW_OPENGL_CORE_PROFILE,
            "Context is not a core profile");
    }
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
    pushClip(230, 10, 50, 50);
    pushClip(250, 30, 70, 70);
    const auto clipped = detail::currentClip();
    ok &= check(clipped.x == 250 && clipped.y == 30 && clipped.width == 30 && clipped.height == 30,
        "Nested scissor is not the intersection");
    drawRect(230, 10, 90, 90, COLOR_GREEN);
    popClip();
    const auto restored = detail::currentClip();
    ok &= check(restored.x == 230 && restored.y == 10 && restored.width == 50 && restored.height == 50,
        "Nested clipping did not restore the parent scissor");
    popClip();
    detail::pushLayer(detail::Layer::Modal);
    drawRect(320, 10, 50, 50, COLOR_RED);
    detail::popLayer();
    drawRect(320, 10, 50, 50, COLOR_BLUE);
    for (int i = 0; i < 100; ++i) drawRect(400 + i, 10, 1, 1, COLOR_WHITE);
    detail::submitDrawing();
    const auto stats = rendererStats();
    ok &= check(stats.submissions > 100 && stats.drawCalls < stats.submissions && stats.triangles > 100,
        "Adjacent geometry was not batched");
    ok &= check(backend == RendererBackend::Core
        ? stats.drawCalls == 4 && stats.uploadedBytes > 0
        : stats.drawCalls == 5 && stats.uploadedBytes == 0,
        "Core did not merge the glyph and solid batches, or mixed clip or layer state");
    std::vector<unsigned char> pixels(static_cast<std::size_t>(pixelWidth) * pixelHeight * 4);
    glReadPixels(0, 0, pixelWidth, pixelHeight, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    bool fractionalCoverage = false;
    for (int y = pixelHeight - static_cast<int>(60 * densityY); y < pixelHeight - 2; ++y) {
        for (int x = 2; x < static_cast<int>(195 * densityX); ++x) {
            const auto red = pixels[(static_cast<std::size_t>(y) * pixelWidth + x) * 4];
            fractionalCoverage |= red > 0 && red < 255;
        }
    }
    ok &= check(fractionalCoverage, "Font atlas produced no antialiased pixels");
    const auto pixel = [&](int x, int y, int channel) {
        return pixels[(static_cast<std::size_t>(pixelHeight - 1 - static_cast<int>(y * densityY))
            * pixelWidth + static_cast<int>(x * densityX)) * 4 + channel];
    };
    ok &= check(pixel(260, 40, 1) > 220 && pixel(240, 40, 1) < 100 && pixel(290, 40, 1) < 100,
        "Framebuffer clipping leaked outside the nested intersection");
    ok &= check(pixel(345, 30, 0) > 220 && pixel(345, 30, 2) < 100,
        "Modal was covered by content recorded later");
    beginFrame();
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

    const std::array<unsigned char, 4> rgba{255, 128, 32, 255};
    auto retained = createTexture(1, 1, rgba);
    ok &= check(textureValid(retained) && !createTexture(2, 2, rgba), "Texture validation failed");
    shutdown();
    ok &= check(!textureValid(retained), "Texture survived destruction of its context");
    ok &= check(windowShouldClose() && ctx.imageCache.empty() && !ctx.activeInput,
        "Shutdown left stale context state");
    ok &= check(init(800, 600, "NovaGUI reinitialization", backend), "Reinitialization failed");
    shutdown();
    shutdown();
    return ok ? 0 : 1;
}
