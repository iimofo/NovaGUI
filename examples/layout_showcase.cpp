#include "tinygui.h"
#include <fstream>

namespace {
using namespace tinygui;
using namespace tinygui::layout;
constexpr Color bg{.051, .067, .102}, surface{.09, .115, .164}, inset{.13, .16, .22}, border{.20, .24, .31},
    muted{.64, .70, .79}, mint{.33, .89, .75}, blue{.48, .65, 1}, white{.94, .96, 1};
Style sized(Length w = {}, Length h = {}, Mode mode = Mode::Column, float gap = 0) {
    Style s;
    s.width = w;
    s.height = h;
    s.mode = mode;
    s.gap = gap;
    return s;
}
struct Dashboard {
    Tree t;
    Id bar, title, save, restore, rtl, split, side, handle, list, main, heading, group, summary, grid,
        cards[4], tabs, vol, lat, plots, volume, latency;
    LayoutDirection dir = LayoutDirection::LTR;
    std::string status = "Layout showcase";
    DockHandle dockTitle;
    Dashboard() {
        auto s = sized({}, {}, Mode::Column, 18);
        s.padding = all(22);
        t.set(root, s);
        bar = t.add(root, sized({}, px(38), Mode::Flex, 8));
        title = t.add(bar, sized(weight()));
        save = t.add(bar, sized(px(74)));
        restore = t.add(bar, sized(px(82)));
        rtl = t.add(bar, sized(px(92)));
        split = t.add(root, sized({}, weight(), Mode::Split, 20), 1);
        s = sized();
        s.minWidth = 180;
        s.maxWidth = 340;
        s.padding = all(8);
        side = t.add(split, s);
        handle = t.add(side, sized({}, px(54)));
        s = sized({}, weight());
        s.overflow = Overflow::Scroll;
        s.intrinsicHeight = 10000 * 46;
        list = t.add(side, s, 2);
        s = sized({}, {}, Mode::Column, 14);
        s.minWidth = 425;
        s.overflow = Overflow::Scroll;
        main = t.add(split, s, 3);
        heading = t.add(main, sized({}, px(46)));
        s = sized({}, {}, Mode::Column, 10);
        group = t.add(main, s, 4);
        summary = t.add(group, sized({}, px(26)));
        grid = t.add(group, sized({}, {}, Mode::Grid, 10));
        for (auto &id : cards)
            id = t.add(grid, sized({}, px(108)));
        tabs = t.add(main, sized({}, px(34), Mode::Row, 6));
        vol = t.add(tabs, sized(px(104)));
        lat = t.add(tabs, sized(px(104)));
        plots = t.add(main, sized({}, px(268), Mode::Tabs), 5);
        volume = t.add(plots, sized({}, weight()));
        latency = t.add(plots, sized({}, weight()));
    }
    bool mirrored() const { return dir == LayoutDirection::RTL; }
    float x(Rect r, float offset, float width) const { return leadingX(r.x, r.width, offset, width, dir); }
    void text(Rect r, float pad, float y, const char *str, FontStyle font = BODY_FONT, Color c = white) {
        alignedLabel(r.x + pad, r.y + y, r.width - 2 * pad, font.size + 6, str, font, c,
                     mirrored() ? TextAlign::Right : TextAlign::Left);
    }
    void arrange(float w, float h) {
        t.layout({0, 0, w, h}, dir);
        auto s = t.style(grid);
        s.columns = t[main].bounds.width >= 720 ? 4 : 2;
        t.set(grid, s);
        t.layout({0, 0, w, h}, dir);
    }
    void input() {
        auto click = [&](Id i) { return pressed(100 + i, t[i]); };
        if (click(rtl))
            dir = mirrored() ? LayoutDirection::LTR : LayoutDirection::RTL;
        if (click(save)) {
            std::ofstream out("nova-layout.txt");
            out << mirrored() << '\n' << t.save();
            out.close();
            status = out ? "Layout saved" : "Save failed";
        }
        if (click(restore)) {
            std::ifstream in("nova-layout.txt");
            bool savedRTL = false;
            in >> savedRTL;
            std::string data((std::istreambuf_iterator<char>(in)), {});
            if (t.restore(data)) {
                dir = savedRTL ? LayoutDirection::RTL : LayoutDirection::LTR;
                status = "Layout restored";
            } else
                status = "No valid layout";
        }
        if (click(summary))
            toggleGroup(t, group);
        if (click(vol))
            selectTab(t, plots, 0);
        if (click(lat))
            selectTab(t, plots, 1);
        splitView(t, split, 500);
        dockTitle.submit(t, split, t[handle], 100 + handle, dir);
        scrollPanel(t, list, 46);
        scrollPanel(t, main, 42);
    }
    void buttonBox(Id id, const char *str, bool active = false) {
        Clip clip(t[id]);
        auto r = t[id].bounds;
        panel(t[id], active ? mint : t[id].contains(ctx.mouseX, ctx.mouseY) ? border : inset, 7);
        alignedLabel(r.x, r.y, r.width, r.height, str, {14, FontWeight::Semibold}, active ? bg : white);
    }
    void sidebar() {
        panel(t[side], surface);
        auto r = t[handle].bounds;
        text(r, 10, 1, "Deployments", {16, FontWeight::Semibold});
        text(r, 10, 25, "Drag or click to dock", CAPTION_FONT, mint);
        auto d = t[split].divider;
        drawRoundedRect(d.x + d.width / 2 - 2, d.y + d.height / 2 - 26, 4, 52, 2,
                        ctx.inputRouter.capture == 500 ? mint : border);
        auto &b = t[list];
        Clip clip(b);
        r = b.bounds;
        auto range = visibleRows(b.offset, r.height, 46, 10000);
        const char *regions[] = {"Frankfurt", "Singapore", "Sydney", "London", "Tokyo", "Montreal"};
        for (size_t j = range.first; j < range.end; ++j) {
            Rect row{r.x, r.y + j * 46.f - b.offset, r.width, 44};
            if (!j)
                drawRoundedRect(row.x, row.y, row.width, 44, 6, inset);
            drawCircle(x(row, 14, 8) + 4, row.y + 22, 4, j % 7 == 5 ? blue : mint);
            text(row, 32, 3, regions[j % 6]);
            char buf[48];
            std::snprintf(buf, sizeof buf, "Cluster  %05u", unsigned(j + 1));
            text(row, 32, 22, buf, CAPTION_FONT, muted);
        }
        float thumb = std::max(26.f, r.height * r.height / 460000);
        drawRoundedRect(x(r, r.width - 4, 3),
                        r.y + (r.height - thumb) * b.offset / std::max(1.f, b.maxScroll), 3, thumb, 1,
                        border);
    }
    void metrics() {
        const char *names[] = {"Requests", "Availability", "P95 latency", "Active hosts"};
        const char *values[] = {"2.84 M", "99.98%", "42 ms", "1,284"};
        const char *deltas[] = {"+ 12.6%", "+ 0.04%", "- 8 ms", "+ 24"};
        for (int j = 0; j < 4; ++j) {
            auto &b = t[cards[j]];
            Clip clip(b);
            panel(b, surface);
            auto r = b.bounds;
            text(r, 16, 12, names[j], BODY_FONT, muted);
            text(r, 16, 35, values[j], HEADING_FONT);
            text(r, 16, 78, deltas[j], CAPTION_FONT, mint);
            for (int k = 0; k < 8; ++k) {
                float height = 6 + float((k * 7 + j * 5) % 13) + k;
                drawRoundedRect(x(r, r.width - 19 - k * 6, 4), r.y + 92 - height, 4, height, 2,
                                j % 2 ? blue : mint);
            }
        }
    }
    void chart() {
        bool second = t.state(plots).tab;
        auto &b = t[second ? latency : volume];
        Clip clip(b);
        panel(b, surface);
        groupBox(b, second ? "Response time   /   milliseconds" : "Request volume   /   thousands", border,
                 dir);
        auto r = b.bounds;
        for (int j = 0; j < 5; ++j) {
            float y = r.y + 56 + j * 39;
            drawLine(r.x + 22, y, r.x + r.width - 22, y, border);
        }
        float step = (r.width - 44) / 48;
        for (int k = 0; k < 48; ++k) {
            float v = second ? 72 + 20 * std::cos(k * .38f) + (k % 13 == 0 ? 47 : 0)
                             : 76 + 35 * std::sin(k * .24f) + k * .8f + 14 * std::sin(k * 1.7f);
            drawRoundedRect(x(r, 22 + k * step, step * .66f), r.y + 212 - v, step * .66f, v, step * .22f,
                            second ? blue : mint);
        }
        const char *times[] = {"00:00", "06:00", "12:00", "18:00", "24:00"};
        for (int k = 0; k < 5; ++k)
            alignedLabel(x(r, 15 + k * (r.width - 76) / 4, 46), r.y + 224, 46, 22, times[k], CAPTION_FONT,
                         muted);
    }
    void draw(float w, float h) {
        arrange(w, h);
        input();
        arrange(w, h);
        drawRect(0, 0, w, h, bg);
        auto r = t[title].bounds;
        drawRoundedRect(x(r, 0, 36), r.y + 1, 36, 36, 10, mint);
        alignedLabel(x(r, 0, 36), r.y, 36, 38, "N", SECTION_FONT, bg);
        text(r, 48, 6, ("NovaGUI    /    " + status).c_str(), SECTION_FONT);
        buttonBox(save, "Save");
        buttonBox(restore, "Restore");
        buttonBox(rtl, mirrored() ? "RTL  On" : "RTL  Off", mirrored());
        sidebar();
        {
            Clip scope(t[main]);
            text(t[heading].bounds, 0, 2, "Service overview", HEADING_FONT);
            text(t[summary].bounds, 0, 2, t.state(group).collapsed ? "+   Key metrics" : "-   Key metrics",
                 {15, FontWeight::Semibold}, mint);
            if (!t.state(group).collapsed)
                metrics();
            buttonBox(vol, "Traffic", !t.state(plots).tab);
            buttonBox(lat, "Latency", t.state(plots).tab);
            chart();
        }
        if (dockTitle.dragging) {
            auto r = t[split].bounds;
            drawRoundedBorder(ctx.mouseX < r.x + r.width / 2 ? r.x : r.x + r.width - t[side].bounds.width,
                              r.y, t[side].bounds.width, r.height, 10, 2, mint);
        }
    }
};
} // namespace
int main() {
    if (!tinygui::init(1080, 690, "NovaGUI Layout Showcase", RendererBackend::Core))
        return 1;
    glfwSwapInterval(1);
    Dashboard ui;
    while (!windowShouldClose()) {
        pollEvents();
        float w, h;
        detail::logicalWindowSize(w, h);
        beginFrame();
        ui.draw(w, h);
        endFrame();
    }
    shutdown();
}
