#include "tinygui.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <string_view>
#include <vector>

namespace {
using namespace tinygui;

constexpr Color page{0.075f, 0.09f, 0.12f};
constexpr Color panel{0.11f, 0.135f, 0.175f};
constexpr Color edge{0.22f, 0.26f, 0.33f};
constexpr Color muted{0.68f, 0.75f, 0.83f};
constexpr Color teal{0.22f, 0.86f, 0.77f};
constexpr Color violet{0.58f, 0.47f, 0.97f};
constexpr Color coral{0.99f, 0.56f, 0.46f};

const char* backendName(RendererBackend backend) {
    return backend == RendererBackend::Legacy ? "Legacy" : "Core";
}

void card(Rect rect, const char* title) {
    drawRoundedRect(rect.x, rect.y, rect.width, rect.height, 12, panel);
    drawRoundedBorder(rect.x, rect.y, rect.width, rect.height, 12, 1, edge);
    label(rect.x + 20, rect.y + 14, title, SECTION_FONT);
}

Texture showcaseTexture() {
    constexpr int size = 96;
    std::array<unsigned char, size * size * 4> rgba{};
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const auto index = (y * size + x) * 4;
            const bool tile = ((x / 12) + (y / 12)) % 2 != 0;
            rgba[index] = static_cast<unsigned char>(tile ? 72 + x : 33);
            rgba[index + 1] = static_cast<unsigned char>(tile ? 120 + y : 46);
            rgba[index + 2] = static_cast<unsigned char>(tile ? 220 : 66);
            rgba[index + 3] = static_cast<unsigned char>(tile ? 240 : 140);
        }
    }
    return createTexture(size, size, rgba);
}

void primitives(Rect r, const Texture& texture) {
    card(r, "Drawing primitives");
    const float x = r.x + 20, y = r.y + 55, w = r.width - 40;
    drawGradientRect(x, y, w, 42, {0.20f, 0.47f, 0.88f}, {0.12f, 0.83f, 0.68f});
    alignedLabel(x, y, w, 42, "Vertex gradient", BUTTON_FONT, COLOR_BLACK);

    const float step = w / 4;
    drawRoundedRect(x + 2, y + 65, step - 14, 55, 13, {0.24f, 0.34f, 0.55f});
    drawRoundedBorder(x + 2, y + 65, step - 14, 55, 13, 3, teal);
    drawCircle(x + step * 1.5f, y + 91, 29, violet);
    drawTriangle({x + step * 2.5f, y + 63}, {x + step * 2.87f, y + 119},
        {x + step * 2.13f, y + 119}, coral);
    drawTexturedRect(x + step * 3 + 10, y + 62, step - 18, 59, texture);
    const char* names[] = {"Rounded border", "Circle", "Triangle", "RGBA texture"};
    for (int i = 0; i < 4; ++i)
        alignedLabel(x + i * step, y + 124, step, 24, names[i], CAPTION_FONT, muted);
    drawLine(x + 5, y + 187, x + w * 0.58f, y + 166, teal, 4);
    label(x + w * 0.63f, y + 165, "4 px anti-aliased line", CAPTION_FONT, muted);
}

void typographyPanel(Rect r) {
    card(r, "Typography");
    const float x = r.x + 20;
    char face[150];
    std::snprintf(face, sizeof(face), "%s  /  FreeType + HarfBuzz", fontFamily());
    label(x, r.y + 51, face, CAPTION_FONT, muted);
    label(x, r.y + 76, "AV office \xc2\xb7 R\xc3\xa9sum\xc3\xa9", HEADING_FONT, teal);
    constexpr FontWeight weights[] = {FontWeight::Regular, FontWeight::Medium,
        FontWeight::Semibold, FontWeight::Bold};
    const char* names[] = {"Regular", "Medium", "Semibold", "Bold"};
    for (int i = 0; i < 4; ++i) {
        const float y = r.y + 123 + i * 29;
        label(x, y, names[i], {18, weights[i]});
        label(x + 120, y + 3, "The quick brown fox", {14, weights[i]}, muted);
    }
}

void clippingPanel(Rect r, const Texture& texture) {
    card(r, "Clipping and transparency");
    const float x = r.x + 20, y = r.y + 55, w = r.width - 40;
    const Rect parent{x + 8, y + 5, w - 16, 165};
    const Rect child{x + w * 0.51f, y + 31, w * 0.52f, 113};
    drawRoundedRect(x, y, w, 175, 9, {0.07f, 0.09f, 0.14f});
    pushClip(parent.x, parent.y, parent.width, parent.height);
    drawCircle(x + w * 0.23f, y + 88, 110, {0.53f, 0.36f, 0.94f, 0.70f});
    drawCircle(x + w * 0.41f, y + 102, 76, {0.23f, 0.84f, 0.74f, 0.70f});
    pushClip(child.x, child.y, child.width, child.height);
    drawTexturedRect(child.x - 19, child.y - 20, child.width + 55, 170, texture,
        {1, 1, 1, 0.80f});
    popClip();
    drawRoundedBorder(child.x, child.y, child.width, child.height, 0, 2, coral);
    popClip();
    drawRoundedBorder(parent.x, parent.y, parent.width, parent.height, 0, 1, teal);
    label(x, y + 191, "Teal: parent clip     Coral: child clip", CAPTION_FONT, muted);
}

void widgetPanel(Rect r) {
    card(r, "Interactive widgets");
    static InputState state;
    static bool checked = true, dropdownOpen = false;
    static float sliderValue = 0.64f;
    static int selected = 0, dropdownSelection = 0, tab = 0;
    const char* tabs[] = {"Controls", "List box"};
    const char* options[] = {"Teal", "Violet", "Coral"};
    const float x = r.x + 20, y = r.y + 55, w = r.width - 40;
    tabBar(x, y, w, 29, tabs, 2, tab);
    if (tab == 0) {
        input(x, y + 42, w * 0.59f, 34, state, "Type here");
        checkbox(x + w * 0.64f, y + 50, 17, "Enabled", checked);
        slider(x, y + 90, w * 0.59f, 19, sliderValue);
        progressBar(x, y + 126, w * 0.59f, 9, sliderValue, teal);
        dropdown(x + w * 0.64f, y + 90, w * 0.36f, 29, options, 3, dropdownSelection, dropdownOpen);
        if (button(x, y + 154, 128, 32, "Open modal"))
            alert("Renderer showcase", "The modal renders above menus, popups, and content.");
    } else {
        listBox(x, y + 43, w, 76, options, 3, selected);
        label(x, y + 134, "Select a row to inspect list focus", CAPTION_FONT, muted);
    }
}

int showcase(RendererBackend backend) {
    if (!init(1100, 755, "NovaGUI Renderer Showcase", backend)) return 1;
    glfwSwapInterval(1);
    setGpuProfiling(true);
    glfwSetCharCallback(ctx.window, [](GLFWwindow*, unsigned int codepoint) { onChar(codepoint); });
    glfwSetKeyCallback(ctx.window, [](GLFWwindow*, int key, int scan, int action, int mods) {
        onKey(key, scan, action, mods);
    });
    const auto texture = showcaseTexture();
    while (!windowShouldClose()) {
        pollEvents();
        if (windowShouldClose()) break;
        float w, h;
        detail::logicalWindowSize(w, h);
        const auto previous = rendererStats();
        beginFrame();
        drawRect(0, 0, w, h, page);
        if (easyMenuBar() == 104) break;
        label(28, 43, "NovaGUI Renderer", HEADING_FONT);
        char status[192];
        if (previous.gpuMs >= 0) {
            std::snprintf(status, sizeof(status), "OpenGL %s   /   %zu draws   /   %zu triangles   /   %.2f ms GPU",
                backendName(rendererBackend()), previous.drawCalls, previous.triangles, previous.gpuMs);
        } else {
            std::snprintf(status, sizeof(status), "OpenGL %s   /   %zu draws   /   %zu triangles",
                backendName(rendererBackend()), previous.drawCalls, previous.triangles);
        }
        label(28, 83, status, CAPTION_FONT, muted);
        const float column = (w - 76) * 0.5f;
        primitives({28, 113, column, 267}, texture);
        typographyPanel({48 + column, 113, column, 267});
        clippingPanel({28, 400, column, 270}, texture);
        widgetPanel({48 + column, 400, column, 270});
        endFrame();
    }
    shutdown();
    return 0;
}

int benchmark(RendererBackend backend) {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    if (!init(1100, 740, "NovaGUI Renderer Benchmark", backend)) return 1;
    glfwSwapInterval(0);
    setGpuProfiling(true);
    int pixelWidth, pixelHeight;
    glfwGetFramebufferSize(ctx.window, &pixelWidth, &pixelHeight);
    std::printf("# backend=%s, framebuffer=%dx%d, %s, %s\n", backendName(rendererBackend()),
        pixelWidth, pixelHeight, reinterpret_cast<const char*>(glGetString(GL_VERSION)),
        reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    for (const int count : {100, 1000, 10000}) {
        constexpr int warmup = 12, measured = 60;
        const int columns = count == 100 ? 10 : count == 1000 ? 40 : 125;
        const int rows = (count + columns - 1) / columns;
        const float cellWidth = 1100.0f / columns, cellHeight = 740.0f / rows;
        std::array<double, measured> elapsed{};
        double recordTotal = 0, submitTotal = 0, gpuTotal = 0;
        int gpuFrames = 0;
        RendererStats result;
        bool checked = true;
        for (int frame = -warmup; frame < measured; ++frame) {
            pollEvents();
            const auto start = std::chrono::steady_clock::now();
            beginFrame();
            for (int i = 0; i < count; ++i) {
                const float x = (i % columns) * cellWidth + 1, y = (i / columns) * cellHeight + 1;
                if (i % 10 == 0)
                    checkbox(x, y, std::min(cellWidth, cellHeight) - 2, "", checked);
                else
                    button(x, y, cellWidth - 2, cellHeight - 2, "\xc2\xb7");
            }
            detail::submitDrawing();
            glFinish();
            const auto end = std::chrono::steady_clock::now();
            if (frame < 0) continue;
            result = rendererStats();
            elapsed[frame] = std::chrono::duration<double, std::milli>(end - start).count();
            recordTotal += result.recordingMs;
            submitTotal += result.submissionMs;
            if (result.gpuMs >= 0) {
                gpuTotal += result.gpuMs;
                ++gpuFrames;
            }
        }
        const auto error = glGetError();
        if (error != GL_NO_ERROR) {
            std::fprintf(stderr, "Benchmark OpenGL error: 0x%x\n", error);
            shutdown();
            return 1;
        }
        double sum = 0;
        for (const auto ms : elapsed) sum += ms;
        std::sort(elapsed.begin(), elapsed.end());
        const double mean = sum / measured;
        std::printf("%s,%d,%.3f,%.3f,%.2f,%.3f,%.3f,%.3f,%zu,%zu\n",
            backendName(rendererBackend()), count, mean, elapsed[56], 1000 / mean,
            recordTotal / measured, submitTotal / measured, gpuFrames ? gpuTotal / gpuFrames : -1,
            result.drawCalls, result.triangles);
    }
    shutdown();
    return 0;
}
}

int main(int argc, char** argv) {
    auto backend = tinygui::RendererBackend::Automatic;
    bool runBenchmark = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--legacy") backend = tinygui::RendererBackend::Legacy;
        else if (arg == "--core") backend = tinygui::RendererBackend::Core;
        else if (arg == "--benchmark") runBenchmark = true;
        else {
            std::fprintf(stderr, "Usage: novagui_showcase [--core|--legacy] [--benchmark]\n");
            return 2;
        }
    }
    if (!runBenchmark) return showcase(backend);
    std::puts("backend,widgets,mean_ms,p95_ms,frames_per_s,record_ms,submit_ms,gpu_ms,draw_calls,triangles");
    if (backend != tinygui::RendererBackend::Automatic) return benchmark(backend);
    const int core = benchmark(tinygui::RendererBackend::Core);
    const int legacy = benchmark(tinygui::RendererBackend::Legacy);
    return core ? core : legacy;
}
