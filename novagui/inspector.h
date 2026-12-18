#pragma once
#include "tinygui.h"
namespace tinygui::ui {
class DeveloperInspector {
    TreeView hierarchy;
    sem::Id selected = sem::root;
    Kit::ChartCursor cursor;
    std::vector<Point> history;

  public:
    DeveloperInspector() {
        sem::session.enabled = true;
        hierarchy.expanded.insert(0);
    }
    void draw(Kit &ui, Rect r, RendererStats stats, WidgetId base) {
        auto tree = sem::session.snapshot;
        auto &t = ui.theme;
        ui.fill(r, t.surface, 0);
        if (!tree || tree->nodes.empty())
            return;
        // Inspector controls must not recursively inspect themselves.
        auto frame = std::move(sem::session.frame);
        std::vector<TreeNode> rows;
        std::vector<const sem::Node *> nodes;
        auto visit = [&](auto &&self, const sem::Node &n, unsigned depth) -> void {
            rows.push_back({n.name.empty() ? n.role : n.name, depth});
            nodes.push_back(&n);
            for (auto id : n.children)
                self(self, *tree->find(id), depth + 1);
        };
        visit(visit, tree->nodes.front(), 0);
        auto band = [&](float y, float h = 23) { return Rect{r.x + 16, r.y + y, r.width - 32, h}; };
        ui.caption(band(12), "DEVELOPER     /     LIVE HIERARCHY");
        float height = std::max(70.f, r.height - 466);
        hierarchy.list.selection.clear();
        for (size_t i = 0; i < nodes.size(); ++i)
            if (nodes[i]->id == selected)
                hierarchy.list.selection.insert(i);
        if (ui.treeView(base, band(42, height), rows, hierarchy) && !hierarchy.list.selection.empty())
            selected = nodes.at(*hierarchy.list.selection.begin())->id;
        auto p = tree->find(selected);
        if (!p)
            p = nodes.front();
        auto b = p->bounds;
        auto outline = [&](float d, Color c) {
            if (b.width > 2 * d && b.height > 2 * d)
                drawRectOutline(b.x + d, b.y + d, b.width - 2 * d, b.height - 2 * d, c);
        };
        if (p->id != sem::root) {
            if (p->margin)
                outline(-p->margin, t.error);
            if (p->padding)
                outline(p->padding, t.success);
            outline(0, t.accent);
        }
        float y = height + 52;
        auto line = [&](const char *fmt, auto... args) {
            char buf[160];
            std::snprintf(buf, sizeof buf, fmt, args...);
            ui.caption(band(y), buf);
            y += 24;
        };
        line("%s    /    %llu    %s %s", p->role.c_str(), (unsigned long long)p->id,
             p->enabled ? "" : "disabled", p->selected ? "selected" : "");
        line("x %.0f   y %.0f     %.0f x %.0f     %s", b.x, b.y, b.width, b.height,
             p->clipped ? "CLIPPED" : "");
        line("Padding %.0f    Margin %.0f    Actions %u", p->padding, p->margin, p->actions);
        line("Focus %llu    Capture %llu", (unsigned long long)ctx.inputRouter.focus,
             (unsigned long long)ctx.inputRouter.capture);
        size_t missing = 0, clipped = 0;
        for (auto n : nodes) {
            missing += n->name.empty();
            clipped += n->clipped;
        }
        line("%zu clipped    %zu unnamed    %zu duplicate IDs", clipped, missing, tree->duplicates);
        line("Corner radius    %.1f", t.radius);
        ui.slider(base + 1, band(y, 28), t.radius, 0, 20);
        y += 32;
        line("Padding    %.1f", t.padding);
        ui.slider(base + 2, band(y, 28), t.padding, 4, 24);
        y += 36;
        auto a = atlasStats();
        line("%zu draws    %zu textures    %zu pages    %zu glyphs", stats.drawCalls, stats.liveTextures,
             a.pages, a.glyphs);
        double cpu = stats.recordingMs + stats.submissionMs;
        line("CPU %.2f ms       GPU %.2f ms", cpu, stats.gpuMs);
        if (history.size() == 120)
            history.erase(history.begin());
        history.push_back({0, float(cpu)});
        for (size_t i = 0; i < history.size(); ++i)
            history[i].x = float(i);
        Kit::Chart chart;
        chart.type = Kit::Plot(6);
        chart.title = "CPU time";
        if (history.size() > 1)
            ui.chart(base + 3, band(y, 96), history, chart, cursor);
        sem::session.frame = std::move(frame);
    }
};
} // namespace tinygui::ui
