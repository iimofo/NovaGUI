#include "tinygui.h"
#include "desktop.h"
#include <cstdlib>
#include <thread>
#include <atomic>
#include <fstream>
#include <iostream>
using namespace tinygui;
using namespace tinygui::ui;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::cerr << __LINE__ << " failed " << #x << "\n";                                               \
            std::exit(1);                                                                                    \
        }                                                                                                    \
    } while (false)
static constexpr std::string_view names[] = {"Alpha", "Beta", "Gamma"};
void testAsync() {
    std::atomic_int reads = 0;
    Model m{1000000, std::span(names).first(1), [&](size_t i, size_t) {
                ++reads;
                return names[i % 3];
            }};
    Table t;
    AsyncQuery jobs;
    t.sort(0);
    jobs.refresh(t, m, "alpha");
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!reads && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    CHECK(reads > 0);
    m.rows = 300;
    ++m.revision;
    jobs.refresh(t, m, "gamma");
    t.sort(0);
    jobs.refresh(t, m, "beta");
    while (!jobs.refresh(t, m, "beta")) {
        CHECK(std::chrono::steady_clock::now() < deadline);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    CHECK(t.count() == 100 && t.row(0) == 1 && t.descending);
    jobs.refresh(t, m, "alpha");
    jobs.cancel();
    CHECK(!jobs.busy());
}
void logic() {
    testAsync();
    {
        Table retry;
        bool fail = true;
        Model model{3, names, [&](size_t i, size_t) {
            if (fail && i == 1) throw std::runtime_error("provider unavailable");
            return names[i];
        }};
        try {
            retry.refresh(model, "a");
            CHECK(false);
        } catch (const std::runtime_error &) {
            fail = false;
        }
        retry.refresh(model, "a");
        CHECK(retry.count() == 3);
    }
    auto dark = preset(Scheme::Dark), light = preset(Scheme::Light);
    CHECK(light.canvas.r > dark.canvas.r);
    auto contrast = preset(Scheme::HighContrast);
    CHECK(contrast.border >= 2 && contrast.highContrast);
    CHECK(importTheme(exportTheme(contrast), light) && light.highContrast);
    auto original = exportTheme(dark);
    CHECK(importTheme(original, light) && exportTheme(light) == original);
    CHECK(!importTheme(R"({"radius":4,"opacity":2})", light) && exportTheme(light) == original);
    CHECK(!importTheme(R"({"spacing":4,"spacing":6})", light));
    CHECK(importTheme(R"({"spacing":8,"accent.g":0.4,"reducedMotion":1})", light));
    CHECK(light.spacing == 8 && light.reducedMotion && light.accent.g == .4f);
    dark.setAccent({1, 1, 1});
    CHECK(dark.onAccent.r == 0);
    Motion m;
    dark.duration = 1;
    CHECK(m.target(1, 5, dark) == 0);
    CHECK(m.value(5.5, dark) == .5f);
    CHECK(m.target(0, 5.5, dark) == .5f && m.value(6, dark) == .25f);
    CHECK(m.value(6, light) == 0);
    Motion slow, fast;
    slow.target(1, 0, dark);
    fast.target(1, 0, dark);
    for (int j = 0; j <= 30; ++j)
        slow.target(1, j / 60., dark);
    for (int j = 0; j <= 72; ++j)
        fast.target(1, j / 144., dark);
    CHECK(slow.value(.5, dark) == fast.value(.5, dark));
    CHECK(mix(Rect{0, 0, 20, 10}, Rect{8, 4, 40, 30}, .5f).width == 30);
    CHECK(fade(dark.accent, .4f).a == .4f);
    Model data{3, std::span(names).first(1), [](size_t r, size_t) { return names[2 - r]; }};
    Table t;
    t.refresh(data);
    CHECK(t.order.empty() && t.count() == 3);
    t.sort(0);
    t.refresh(data);
    CHECK(t.row(0) == 2);
    t.select(0);
    t.select(1, true);
    CHECK(t.selection.size() == 2);
    t.select(2, false, true);
    CHECK(t.selection.size() == 2 && t.selection.contains(0));
    t.sort(0);
    t.refresh(data);
    CHECK(t.row(0) == 0);
    t.refresh(data, "BeT");
    CHECK(t.count() == 1 && t.row(0) == 1);
    t.refresh(data, "missing");
    CHECK(!t.count());
    CHECK(layout::visibleRows(31999904, 96, 32, 1000000).first == 999997);
    Kit ui;
    ui.direction = LayoutDirection::RTL;
    CHECK(ui.slice({10, 0, 100, 20}, 5, 20).x == 85);
}
void frame() {
    detail::submitDrawing();
    ctx.inputRouter.finish(ctx.mouseDown);
    CHECK(glGetError() == GL_NO_ERROR);
}
void key(int k, int mods = 0) {
    ctx.inputRouter.pending.push_back({detail::EventKind::Key, k, mods});
}
void press(float x, float y, int mods = 0) {
    ctx.inputRouter.pending.push_back({detail::EventKind::Press, 0, mods, x, y});
}
void focusRings() {
    Kit ui;
    for (auto scheme : {Scheme::Light, Scheme::Dark, Scheme::HighContrast}) {
        ui.theme = preset(scheme);
        for (auto variant : {Variant::Standard, Variant::Primary}) {
            auto draw = [&] {
                beginFrame();
                ui.button(110, {20, 20, 160, 38}, "Focus", variant);
                frame();
                return rendererStats().vertices;
            };
            focusWidget(0);
            draw(); // Warm the font cache and register the tab stop.
            auto plain = draw();
            press(30, 30);
            auto clicked = draw();
            CHECK(focusedWidget() == 110);
            CHECK(draw() == clicked);
            CHECK(scheme == Scheme::HighContrast ? clicked > plain : clicked == plain);
            key(GLFW_KEY_TAB);
            CHECK(draw() > plain && focusedWidget() == 110);
            press(30, 30);
            CHECK(draw() == clicked);
        }
    }
    focusWidget(0);
}
void interaction() {
    Kit ui;
    bool enabled = false;
    int selected = 0;
    MenuState menu;
    auto draw = [&] {
        beginFrame();
        ui.toggle(111, {20, 20, 160, 38}, "Toggle", enabled);
        CHECK(!ui.button(112, {20, 70, 160, 38}, "Disabled", Variant::Primary, Icon::None, {true}));
        ui.comboBox(113, {20, 120, 160, 38}, names, selected, menu);
        ui.messageBox(200, "Test", "Confirm?", true);
        frame();
    };
    draw();
    key(GLFW_KEY_TAB);
    draw();
    CHECK(focusedWidget() == 111);
    key(GLFW_KEY_SPACE);
    draw();
    CHECK(enabled);
    key(GLFW_KEY_TAB);
    draw();
    CHECK(focusedWidget() == 113);
    key(GLFW_KEY_ENTER);
    draw();
    CHECK(ctx.inputRouter.popup == 113);
    key(GLFW_KEY_DOWN);
    draw();
    key(GLFW_KEY_ENTER);
    draw();
    CHECK(selected == 1 && !ctx.inputRouter.popup);
    press(30, 132);
    draw();
    CHECK(ctx.inputRouter.popup);
    press(30, 30);
    draw();
    CHECK(enabled && !ctx.inputRouter.popup);
    press(30, 30);
    draw();
    CHECK(!enabled);
    CHECK(ui.openModal(200));
    draw();
    CHECK(isModalVisible());
    press(30, 30);
    draw();
    CHECK(!enabled && isModalVisible());
    key(GLFW_KEY_ESCAPE);
    draw();
    CHECK(!isModalVisible() && focusedWidget() == 111);
    key(GLFW_KEY_TAB, GLFW_MOD_SHIFT);
    draw();
    CHECK(focusedWidget() == 113);
    ui.direction = LayoutDirection::RTL;
    float v = .5f;
    auto slide = [&] {
        beginFrame();
        ui.slider(450, {10, 10, 122, 36}, v);
        frame();
    };
    slide();
    press(21, 24);
    slide();
    CHECK(v == 1);
    key(GLFW_KEY_RIGHT);
    slide();
    CHECK(v < 1);
    size_t calls = 0;
    Model model{1000000, names, [&](size_t row, size_t) {
                    ++calls;
                    return names[row % 3];
                }};
    Table table;
    auto data = [&] {
        beginFrame();
        ui.table(500, {0, 0, 600, 356}, model, table);
        frame();
    };
    data();
    CHECK(calls == 30 && table.visible == 10 && table.order.empty());
    press(400, 50);
    data();
    press(400, 90, GLFW_MOD_CONTROL);
    data();
    CHECK(table.selection.size() == 2);
    key(GLFW_KEY_END);
    data();
    CHECK(table.selection.contains(999999) && table.visible == 10);
    Kit::Date d;
    d.year = 2024;
    d.month = 2;
    d.day = 31;
    beginFrame();
    ui.datePicker(601, {0, 0, 480, 38}, d);
    frame();
    CHECK(d.day == 29);
    Kit::Palette state;
    CHECK(ui.openModal(300));
    beginFrame();
    ui.commandPalette(300, state, names);
    frame();
    key(GLFW_KEY_ESCAPE);
    beginFrame();
    ui.commandPalette(300, state, names);
    frame();
    CHECK(!ctx.customModal);
}
// Downsample actual RGB framebuffer regions into 4x4 logical-pixel blocks.
// The mean difference tolerates minor differences in rasterization and antialiasing.
void screenshot(bool record, bool dark, float density = 0) {
    Kit ui;
    ui.theme = preset(dark ? Scheme::Dark : Scheme::Light);
    ui.direction = dark ? LayoutDirection::RTL : LayoutDirection::LTR;
    focusWidget(0);
    ctx.mouseX = ctx.mouseY = -1;
    int w, h;
    float lw, lh;
    detail::logicalWindowSize(lw, lh);
    glfwGetFramebufferSize(ctx.window, &w, &h);
    float dx = w / lw, dy = h / lh;
    CHECK(dx > 0 && dy > 0);
    if (density > 0) {
        dx = dy = density;
        w = int(320 * density);
        h = int(160 * density);
        detail::setFontDensity(dx, dy);
        detail::beginDrawing({320, 160, w, h}, ui.theme.canvas);
        ctx.inputRouter.begin(false, false);
    } else
        beginFrame();
    ui.fill({0, 0, 320, 160}, ui.theme.canvas, 0);
    ui.card({8, 8, 304, 144});
    bool on = true;
    float value = .72f;
    ui.button(710, {20, 20, 132, 38}, "Publish", Variant::Primary, Icon::Check);
    ui.toggle(711, {164, 20, 128, 38}, "Active", on);
    ui.slider(712, {20, 70, 280, 34}, value);
    ui.progress({20, 120, 280, 10}, .42f);
    frame();
    int pw = int(std::round(320 * dx)), ph = int(std::round(160 * dy));
    std::vector<unsigned char> pixels(pw * ph * 4);
    glReadPixels(0, h - ph, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    std::vector<unsigned char> rgb;
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 80; x++)
            for (int c = 0; c < 3; c++) {
                int sum = 0, count = 0;
                for (int j = y * ph / 40; j < (y + 1) * ph / 40; ++j)
                    for (int i = x * pw / 80; i < (x + 1) * pw / 80; ++i) {
                        sum += pixels[((ph - j - 1) * pw + i) * 4 + c];
                        ++count;
                    }
                CHECK(count > 0);
                rgb.push_back(sum / count);
            }
    auto path = dark ? "tests/gallery-dark.ppm" : "tests/gallery-light.ppm";
    const std::string header = "P6\n80 40\n255\n";
    if (record) {
        std::ofstream out(path, std::ios::binary);
        out << header;
        out.write((char *)rgb.data(), rgb.size());
        CHECK(out.good());
        return;
    }
    std::ifstream in(path, std::ios::binary);
    std::string ref((std::istreambuf_iterator<char>(in)), {});
    CHECK(ref.starts_with(header) && ref.size() == header.size() + rgb.size());
    double diff = 0;
    for (size_t i = 0; i < rgb.size(); ++i)
        diff += std::abs(int(rgb[i]) - int((unsigned char)ref[header.size() + i]));
    std::cout << path << " density " << dx << " mean RGB error " << diff / rgb.size() << "\n";
    CHECK(diff / rgb.size() < 4.0);
}
int main(int argc, char **argv) {
    logic();
    if (argc == 1)
        return 0;
    if (!desktopAvailable())
        return 77;
    auto backend = std::string_view(argv[1]) == "--legacy" ? RendererBackend::Legacy : RendererBackend::Core;
    CHECK(tinygui::init(800, 600, "Widget regression", backend));
    focusRings();
    interaction();
    sem::session.enabled = true;
    Kit kit;
    bool value = false;
    InputState password;
    password.text = "hidden-value";
    auto submit = [&] {
        beginFrame();
        kit.toggle(121, {10, 10, 120, 40}, "Switch", value);
        kit.button(122, {10, 60, 120, 40}, "Disabled", Variant::Standard, Icon::None, {true});
        kit.password({10, 120, 180, 40}, password);
        endFrame();
    };
    submit();
    CHECK(sem::session.snapshot->find(password.identity.value)->value.empty());
    sem::session.request = {122, sem::Invoke};
    submit();
    CHECK(!sem::session.request.consumed);
    sem::session.request = {121, sem::Invoke};
    submit();
    CHECK(value && sem::session.request.consumed);
    CHECK(kit.openModal(799));
    sem::session.request = {121, sem::Invoke};
    submit();
    CHECK(value && !sem::session.request.consumed);
    kit.closeModal();
    sem::session = {};
    for (bool dark : {false, true})
        screenshot(std::string_view(argv[1]) == "--record", dark);
    if (std::string_view(argv[1]) != "--record")
        for (float density : {1.f, 1.5f, 2.f})
            for (bool dark : {false, true})
                screenshot(false, dark, density);
    shutdown();
}
