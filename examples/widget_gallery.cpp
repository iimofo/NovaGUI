#include "tinygui.h"
#include "novagui/inspector.h"
#ifdef NOVAGUI_MCP
#include "mcp/bridge.h"
#endif
#include <fstream>
#include <iostream>
#ifdef _WIN32
#include <psapi.h>
#endif

namespace {
using namespace tinygui;
using namespace tinygui::ui;
using namespace std::literals;
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point t) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
}
constexpr std::string_view sections[] = {"Controls",    "Text & pickers", "Navigation", "Data table",
                                         "Collections", "Charts",         "Feedback",   "Appearance"};
constexpr std::string_view keywords[] = {
    "buttons variants icon toggle checkbox radio slider range combo box dropdown multi-select tooltip",
    "search password numeric spin date time color input",
    "toolbar breadcrumb tab accordion command palette pagination sidebar split button context menu",
    "sort filter virtualized rows selection",
    "tree list inspector property loading skeleton spinner progress",
    "bar line area pie donut horizontal scatter sparkline",
    "toast message confirmation modal dialog popover banner open save file directory",
    "theme accent spacing radius motion json icon"};
constexpr std::string_view samples[] = {"ui.button(id, rect, \"Publish\", Variant::Primary, Icon::Check);",
                                        "ui.datePicker(id, rect, date);",
                                        "ui.tabBar(id, rect, tabs, state);",
                                        "ui.table(id, rect, model, table, search.text);",
                                        "ui.treeView(id, rect, nodes, tree);",
                                        "ui.chart(id, rect, points, config, cursor);",
                                        "ui.messageBox(id, \"Publish\", \"Apply changes?\", true);",
                                        "ui.theme = preset(Scheme::Dark);"};
constexpr std::string_view options[] = {"Design", "Engineering", "Research"};
constexpr std::string_view actions[] = {"Duplicate", "Rename", "Archive"};
constexpr std::string_view columns[] = {"Project", "Region", "Service", "Status"};
struct Dataset {
    std::vector<std::string> projects;
    Model model;
    explicit Dataset(size_t count)
        : model{count, columns, [this](size_t row, size_t col) -> std::string_view {
                    static constexpr std::string_view cities[] = {"London",  "Berlin", "Singapore",
                                                                  "Seattle", "Dubai",  "Lisbon"};
                    static constexpr std::string_view services[] = {"Storage", "Database", "Compute",
                                                                    "Routing"};
                    switch (col) {
                    case 0:
                        return projects[row];
                    case 1:
                        return cities[row % 6];
                    case 2:
                        return services[row % 4];
                    default:
                        return row % 9 ? "Healthy" : "Provisioning";
                    }
                }} {
        projects.reserve(count);
        for (size_t i = 0; i < count; ++i)
            projects.push_back("Workspace " + std::to_string(1000000 + i));
    }
};
Rect band(Rect r, float y, float height = 36) {
    return {r.x, r.y + y, r.width, height};
}
struct Gallery {
    Kit ui;
    layout::Tree tree;
    layout::Id nav, main, grid;
    int section = 0, scheme = 0, radio = 1, choice = 0, number = 24, page = 0, plotPage = 0;
    bool disabled = false, enabled = true, checked = true, open = true;
    float value = .64f, low = .22f, high = .77f;
    InputState query, password, search, filter, invalid;
    Number spin, numeric;
    int amount = 12;
    Kit::Date date;
    Kit::Time clock;
    Kit::Tabs tabs;
    Kit::Palette palette;
    MenuState themes, combo, multi, split, context;
    std::set<int> selected = {0, 2};
    Toast toast;
    std::vector<std::string_view> tabNames = {"Files", "History", "Details"};
    Dataset data{10000};
    Table table, list;
    AsyncQuery tableQuery;
    TreeView treeView;
    Kit::ChartCursor cursors[8];
    RendererStats stats;
    std::vector<Point> curve;
    Gallery() {
        sem::session.title="NovaGUI Widget Gallery";
        sem::session.labels[102]={"Theme","Select the gallery color scheme"};
        sem::session.labels[130]={"Volume","Playback volume"};
        sem::session.labels[query.identity.value]={"Component search","Filter navigation"};
        sem::session.labels[filter.identity.value]={"Filter rows","Filter the workspace table"};
        sem::session.labels[palette.query.identity.value]={"Command search","Find a command"};
        layout::Style s;
        s.mode = layout::Mode::Row;
        s.padding = layout::all(20);
        s.gap = 24;
        tree.set(0, s);
        s = {};
        s.width = layout::px(212);
        nav = tree.add(0, s);
        s = {};
        s.width = layout::weight();
        s.overflow = layout::Overflow::Scroll;
        main = tree.add(0, s);
        s = {};
        s.mode = layout::Mode::Grid;
        s.gap = 16;
        s.margin.top = 104;
        grid = tree.add(main, s);
        s = {};
        s.height = layout::px(188);
        for (int i = 0; i < 4; ++i)
            tree.add(grid, s);
        for (int i = 0; i < 80; ++i)
            curve.push_back({float(i), float(42 + 15 * std::sin(i * .21) + i * .37 + 4 * std::cos(i * .73))});
        treeView.expanded = {0, 1};
    }
    void notify(std::string str) { toast = {std::move(str), ui.now, 2.4f}; }
    void go(int i) {
        section = i;
        tree.scroll(main, -1e6f);
    }
    void layoutPage(float w, float h) {
        auto s = tree.style(nav);
        s.width = layout::px(w < 960 ? 168 : 212);
        tree.set(nav, s);
        s = tree.style(grid);
        s.columns = w < 960 && section != 3 ? 1 : 2;
        s.margin.bottom = 78;
        tree.set(grid, s);
        tree.layout({0, 0, w, h - 34}, ui.direction);
    }
    void navigation() {
        auto r = tree[nav].bounds;
        if(auto*n=sem::expose(900,r,"group","Components",sem::None))n->padding=14;
        sem::Group side(900);
        ui.card(r);
        r = inset(r, 14);
        auto &t = ui.theme;
        ui.fill(ui.slice(band(r, 4, 36), 0, 36), t.accent);
        ui.icon(ui.slice(band(r, 4, 36), 0, 36), Icon::Grid, t.onAccent, 22);
        ui.text(ui.slice(band(r, 4, 36), 46, r.width - 46), "NovaGUI", t.ink, {19, FontWeight::Bold});
        ui.search(band(r, 60), query);
        ui.caption(band(r, 108, 26), "COMPONENTS");
        std::vector<std::string_view> names;
        std::vector<int> indices;
        int active = -1;
        for (int i = 0; i < 8; ++i)
            if (matchesText(sections[i], query.text) || matchesText(keywords[i], query.text)) {
                if (i == section)
                    active = names.size();
                indices.push_back(i);
                names.push_back(sections[i]);
            }
        float pitch = std::min(44.f, (r.height - 196) / 8);
        int pick = ui.sidebar(100, band(r, 140, pitch * names.size()), names, active);
        if (pick >= 0)
            go(indices[pick]);
        if (names.empty())
            ui.caption(band(r, 140), "No matches");
        if (ui.button(101, band(r, r.height - 38), "Commands", Variant::Standard, Icon::Play))
            ui.openModal(601);
    }
    void controls(int index, Rect r) {
        State s{disabled};
        auto a = band(r, 6), b = band(r, 62);
        if (index == 0) {
            if (ui.button(110, ui.cell(a, 0, 2, 10), "Publish", Variant::Primary, Icon::Check, s))
                notify("Changes published");
            if (ui.button(111, ui.cell(a, 1, 2, 10), "Add item", Variant::Standard, Icon::Add, s))
                notify("Item added");
            if (ui.button(112, ui.cell(b, 0, 3, 8), "Remove", Variant::Danger, Icon::None, s))
                notify("Item removed");
            if (ui.iconButton(113, ui.cell(b, 1, 3, 8), Icon::Star, s))
                notify("Added to favorites");
            ui.tooltip(ui.cell(b, 1, 3, 8), "Add to favorites", 113);
            ui.button(114, ui.cell(b, 2, 3, 8), "Locked", Variant::Standard, Icon::None, {true});
        } else if (index == 1) {
            ui.toggle(120, ui.cell(a, 0, 2), "Live sync", enabled, s);
            ui.checkbox(121, ui.cell(a, 1, 2), "Notify me", checked, s);
            ui.radioGroup(122, b, options, radio, s);
        } else if (index == 2) {
            ui.caption(ui.slice(a, 0, 74), "Volume");
            ui.slider(130, ui.slice(a, 78, a.width - 78), value, 0, 1, s);
            ui.caption(ui.slice(b, 0, 74), "Range");
            ui.rangeSlider(131, ui.slice(b, 78, b.width - 78), low, high, 0, 1, s);
        } else {
            ui.comboBox(140, a, options, choice, combo, s);
            ui.multiSelect(141, b, options, selected, multi, s);
        }
    }
    void inputs(int i, Rect r) {
        auto a = band(r, 4), b = band(r, 64);
        if (!i) {
            ui.search(a, search);
            ui.password(b, password);
        }
        if (i == 1) {
            ui.numeric(a, numeric, amount, 0, 999);
            ui.spinBox(210, b, spin, number, 0, 100);
        }
        if (i == 2) {
            ui.datePicker(211, a, date);
            ui.timePicker(212, b, clock);
        }
        if (i == 3) {
            auto c = ui.theme.accent;
            if (ui.colorPicker(213, a, c))
                ui.theme.setAccent(c);
            ui.field(b, invalid, "Required field", {}, {false, false, invalid.text.empty()});
        }
    }
    void navigate(int i, Rect r) {
        auto a = band(r, 4), b = band(r, 62);
        if (!i) {
            int action = ui.toolbar(301, a, actions);
            if (action >= 0)
                notify(std::string(actions[action]));
            if (ui.breadcrumbs(302, b, options) >= 0)
                notify("Path selected");
        }
        if (i == 1) {
            ui.tabBar(303, a, tabNames, tabs);
            if (tabs.close >= 0) {
                tabNames.erase(tabNames.begin() + tabs.close);
                tabs.active = std::max(0, std::min(tabs.active, int(tabNames.size()) - 1));
            }
            if (ui.button(304, b,
                          tabNames.empty() ? "Restore tabs"
                                           : std::string(tabNames[tabs.active]) + "  /  Reset tabs"))
                tabNames = {"Files", "History", "Details"};
        }
        if (i == 2) {
            ui.accordion(305, a, "Workspace", open, 64,
                         [&](Rect body) { ui.pagination(306, band(body, 8), page, 24); });
        }
        if (i == 3) {
            int action = ui.splitButton(307, a, "New project", actions, split);
            if (action >= 0)
                notify(action ? std::string(actions[action - 1]) : "Created project");
            ui.statusBar(b, "Right-click here or press F10");
            int c = ui.contextMenu(308, b, actions, context);
            if (c >= 0)
                notify(std::string(actions[c]));
        }
    }
    void collections(int i, Rect r) {
        static constexpr TreeNode nodes[] = {{"Workspace", 0}, {"Services", 1}, {"API", 2},
                                             {"Web", 2},       {"Notes", 1},    {"Archive", 0}};
        if (!i)
            ui.treeView(410, r, nodes, treeView);
        if (i == 1)
            ui.listView(411, r, options, list);
        if (i == 2) {
            Kit::Property props[] = {{"Visible", [&](Rect box) { ui.toggle(412, box, "Enabled", enabled); }},
                                     {"Opacity", [&](Rect box) { ui.slider(413, box, value); }}};
            ui.inspector(r, props);
        }
        if (i == 3) {
            ui.progress(band(r, 8, 8), value);
            ui.progress(band(r, 34, 8), -1);
            ui.spinner(ui.slice(band(r, 64, 36), 0, 36));
            ui.skeleton(ui.slice(band(r, 68, 26), 50, r.width - 50));
        }
    }
    void charts(int i, Rect r) {
        static constexpr std::string_view titles[] = {"Line", "Area",  "Columns",   "Horizontal",
                                                      "Pie",  "Donut", "Sparkline", "Scatter"};
        static constexpr Point values[] = {{1, 38}, {2, 28}, {3, 20}, {4, 14}};
        static constexpr std::string_view labels[] = {"North", "West", "East", "South"};
        int k = i + plotPage * 4;
        bool small = k >= 2 && k <= 5;
        Kit::Chart config;
        config.type = Kit::Plot(k);
        config.title = titles[k];
        if (small)
            config.labels = labels;
        ui.chart(440 + k, r, small ? std::span<const Point>(values) : std::span<const Point>(curve), config,
                 cursors[k]);
    }
    void feedback(int i, Rect r) {
        auto a = band(r, 4), b = band(r, 62);
        if (i == 0) {
            if (ui.button(510, a, "Show toast", Variant::Primary))
                notify("Settings saved");
            ui.banner(b, "All systems operational");
        }
        if (i == 1) {
            if (ui.button(511, a, "Message box"))
                ui.openModal(610);
            if (ui.button(512, b, "Confirmation"))
                ui.openModal(611);
        }
        if (i == 2) {
            ui.popover(513, a, "A popover uses the popup input layer.");
            if (ui.button(514, b, "Custom modal"))
                ui.openModal(612);
        }
        if (i == 3) {
            for (int j = 0; j < 3; ++j) {
                if (ui.button(515 + j, band(r, j * 40, 34),
                              j == 0   ? "Open file"
                              : j == 1 ? "Save as"
                                       : "Choose folder",
                              Variant::Standard, Icon::Folder)) {
                    auto result = fileDialog(ctx.window, FileAction(j));
                    notify(result.status == FileStatus::Chosen      ? "Path selected"
                           : result.status == FileStatus::Cancelled ? "Cancelled"
                                                                    : "Unavailable");
                }
            }
        }
    }
    void appearance(int i, Rect r) {
        auto &t = ui.theme;
        auto a = band(r, 4), b = band(r, 62);
        if (i == 0) {
            auto c = t.accent;
            if (ui.colorPicker(710, a, c))
                t.setAccent(c);
            ui.toggle(711, b, "Reduced motion", t.reducedMotion);
        }
        if (i == 1) {
            ui.caption(ui.slice(a, 0, 70), "Radius");
            ui.slider(712, ui.slice(a, 78, a.width - 78), t.radius, 0, 16);
            ui.caption(ui.slice(b, 0, 70), "Border");
            ui.slider(713, ui.slice(b, 78, b.width - 78), t.border, 0, 4);
        }
        if (i == 2) {
            for (int j = 1; j <= 16; ++j)
                ui.icon(ui.cell(j <= 8 ? a : b, (j - 1) % 8, 8), Icon(j), t.accent, 22);
        }
        if (i == 3) {
            if (ui.button(714, a, "Export theme.json")) {
                std::ofstream out("theme.json");
                out << exportTheme(t);
                out.close();
                notify(out ? "Theme exported" : "Write failed");
            }
            if (ui.button(715, b, "Import theme.json")) {
                std::ifstream in("theme.json");
                std::string data((std::istreambuf_iterator<char>(in)), {});
                notify(importTheme(data, t) ? "Theme imported" : "Invalid theme");
            }
        }
    }
    void draw(float w, float h) {
        ui.begin(glfwGetTime());
        layoutPage(w, h);
        auto &t = ui.theme;
        ui.fill({0, 0, w, h}, t.canvas, 0);
        navigation();
        auto m = tree[main].bounds;
        {
            if(auto*n=sem::expose(901,m,"pane",sections[section],sem::Scroll)){
                n->max=tree[main].maxScroll;n->number=tree[main].offset;n->margin=20;
                if(sem::take(901,sem::Scroll))tree.scroll(main,sem::session.request.number);
            }
            sem::Group pageGroup(901);
            Clip clip(m);
            m.y -= tree[main].offset;
            ui.caption(band(m, 0, 22), "WIDGET GALLERY     /     2.0");
            ui.text(ui.slice(band(m, 23, 42), 0, m.width - 232), sections[section], t.ink, t.heading());
            auto head = band(m, 14, 36);
            static constexpr std::string_view modes[] = {"Light", "Dark", "System", "Contrast"};
            if (ui.comboBox(102, ui.slice(head, m.width - 226, 132), modes, scheme, themes))
                t = preset(Scheme(scheme));
            bool rtl = ui.rtl();
            if (ui.toggle(103, ui.slice(head, m.width - 90, 90), "RTL", rtl))
                ui.direction = rtl ? LayoutDirection::RTL : LayoutDirection::LTR;
            if (section == 0)
                ui.toggle(104, ui.slice(band(m, 65, 30), 0, 230), "Disable examples", disabled);
            else if (section == 5)
                ui.pagination(105, ui.slice(band(m, 62, 34), 0, 180), plotPage, 2);
            else
                ui.caption(
                    band(m, 65, 30),
                    section == 3
                        ? "Click a header to sort. Drag its edge to resize. Ctrl or Shift selects rows."
                        : "Live examples   /   Tab to move focus");
            static constexpr const char *titles[][4] = {
                {"Buttons & icons", "Selection", "Sliders", "Combo box & multi-select"},
                {"Search & password", "Numbers & spin box", "Date & time", "Accent & validation"},
                {"Toolbar & breadcrumbs", "Closable tabs", "Accordion & pagination",
                 "Split button & context menu"},
                {},
                {"Tree view", "List view", "Property inspector", "Loading states"},
                {},
                {"Notifications", "Dialogs", "Overlays", "Native file dialogs"},
                {"Accent & motion", "Geometry", "Vector icons", "JSON themes"}};
            auto area = tree[grid].bounds;
            if (section == 3) {
                area.height = 392;
                ui.card(area);
                area = inset(area, 14);
                ui.search(band(area, 0), filter);
                ui.table(420, band(area, 48, area.height - 48), data.model, table, filter.text,{},true,&tableQuery);
            } else
                for (int i = 0; i < 4; ++i) {
                    auto &box = tree[grid + i + 1];
                    if (box.clip.height <= 0)
                        continue;
                    auto groupId=part(902,section*4+i);
                    if(auto*n=sem::expose(groupId,box.bounds,"group",section==5?"Chart":titles[section][i],sem::None))n->padding=16;
                    sem::Group cardGroup(groupId);
                    ui.card(box.bounds);
                    auto r = inset(box.bounds, 16);
                    if (section != 5) {
                        ui.text(band(r, 0, 28), titles[section][i], t.ink, {16, FontWeight::Semibold});
                        r.y += 40;
                        r.height -= 40;
                    }
                    switch (section) {
                    case 0:
                        controls(i, r);
                        break;
                    case 1:
                        inputs(i, r);
                        break;
                    case 2:
                        navigate(i, r);
                        break;
                    case 4:
                        collections(i, r);
                        break;
                    case 5:
                        charts(i, r);
                        break;
                    case 6:
                        feedback(i, r);
                        break;
                    case 7:
                        appearance(i, r);
                        break;
                    }
                }
            auto code = band(area, area.height + 16, 46);
            ui.statusBar(code, "C++     " + std::string(samples[section]));
            layout::scrollPanel(tree, main);
        }
        char info[192];
        std::snprintf(info, sizeof info,
                      "NovaGUI   /   %s      |      CPU %.2f ms      GPU %.2f ms      %zu draws      %zu "
                      "triangles      |      %s",
                      rendererBackend() == RendererBackend::Core ? "Core" : "Legacy",
                      stats.recordingMs + stats.submissionMs, stats.gpuMs, stats.drawCalls, stats.triangles,
                      fontFamily());
        ui.statusBar({0, h - 34, w, 34}, info);
        ui.toast(toast, {(w - 340) / 2, h - 90, 340, 46});
        int target = ui.commandPalette(601, palette, sections);
        if (target >= 0)
            go(target);
        ui.messageBox(610, "NovaGUI", "Your workspace is up to date.");
        if (ui.messageBox(611, "Publish", "Apply changes to the workspace?", true) == DialogResult::Accepted)
            notify("Published");
        ui.modal(612, "Preferences", 410, 220, [&](Rect r) {
            ui.checkbox(613, band(r, 4), "Show notifications", checked);
            if (ui.button(614, band(r, 76), "Done", Variant::Primary))
                ui.closeModal();
        });
    }
};

size_t workingSet() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
        return counters.WorkingSetSize;
#endif
    return 0;
}
void benchmark(Gallery &g) {
    std::cout << "working set before datasets " << workingSet() << "\n";
    float w, h;
    detail::logicalWindowSize(w, h);
    double galleryCpu = 0, galleryGpu = 0, galleryFrame = 0, galleryDraws = 0;
    int measured = 0;
    for (int i = -24; i < 120; ++i) {
        pollEvents();
        auto start = Clock::now();
        beginFrame();
        g.draw(w, h);
        detail::submitDrawing();
        ctx.inputRouter.finish(false);
        glFinish();
        auto stats = rendererStats();
        g.stats = stats;
        if (i < 0)
            continue;
        galleryFrame += ms(start);
        galleryCpu += stats.recordingMs + stats.submissionMs;
        galleryDraws += stats.drawCalls;
        if (stats.gpuMs >= 0) {
            galleryGpu += stats.gpuMs;
            ++measured;
        }
    }
    std::cout << "gallery CPU_ms " << galleryCpu / 120 << " GPU_ms "
              << (measured ? galleryGpu / measured : -1) << " draws " << galleryDraws / 120 << " frame_ms "
              << galleryFrame / 120 << " fps " << 120000 / galleryFrame << "\n";
    for (size_t n : {10000, 100000, 1000000}) {
        auto start = Clock::now();
        Dataset data(n);
        double construction = ms(start);
        Table t;
        size_t resident = workingSet();
        double cpu = 0, gpu = 0, draws = 0, total = 0;
        int samples = 0;
        constexpr int frames = 120;
        for (int j = -24; j < frames; ++j) {
            pollEvents();
            auto tick = Clock::now();
            beginFrame();
            g.ui.begin(glfwGetTime());
            t.scroll = (j + 24) * 32.f;
            g.ui.table(800, {20, 20, 1000, 580}, data.model, t);
            detail::submitDrawing();
            ctx.inputRouter.finish(false);
            glFinish();
            if (j < 0)
                continue;
            total += ms(tick);
            auto stats = rendererStats();
            cpu += stats.recordingMs + stats.submissionMs;
            if (stats.gpuMs >= 0) {
                gpu += stats.gpuMs;
                ++samples;
            }
            draws += stats.drawCalls;
        }
        start = Clock::now();
        t.refresh(data.model, "Dubai");
        auto filterMs = ms(start);
        std::cout << "rows " << n << " dataset_ms " << construction << " working_set " << resident
                  << " visible " << t.visible << " CPU_ms " << cpu / frames << " GPU_ms "
                  << (samples ? gpu / samples : -1) << " draws " << draws / frames << " frame_ms "
                  << total / frames << " fps " << frames * 1000 / total << " filter_ms " << filterMs
                  << " matched " << t.count() << "\n";
    }
}
} // namespace
int main(int argc, char **argv) {
    auto start = Clock::now();
    bool bench = false;
    auto backend = RendererBackend::Core;
    for (int j = 1; j < argc; ++j) {
        if (argv[j] == "--legacy"sv)
            backend = RendererBackend::Legacy;
        if (argv[j] == "--benchmark"sv)
            bench = true;
    }
    std::unique_ptr<DeveloperInspector> inspector;
    for(int i=1;i<argc;++i)if(argv[i]=="--inspector"sv)inspector=std::make_unique<DeveloperInspector>();
    if (!tinygui::init(inspector?1480:1140, 740, "NovaGUI Widget Gallery", backend))
        return 1;
    struct WindowLifetime {
        ~WindowLifetime() { tinygui::shutdown(); }
    } lifetime;
    setGpuProfiling(true);
    glfwSwapInterval(bench ? 0 : 1);
    Gallery app;
    for(int i=1;i<argc;++i)if(argv[i]=="--ime"sv&&!ime::attach(ctx.window))return 3;
    for(int i=1;i<argc;i++)if(argv[i]=="--uia"sv&&!tinygui::access::enable(ctx.window))return 2;
#ifdef NOVAGUI_MCP
    std::unique_ptr<mcp::Bridge> bridge;
    for(int j=1;j<argc;++j)if(argv[j]=="--mcp-readonly"sv||argv[j]=="--mcp-interactive"sv){
        auto mode=argv[j]=="--mcp-interactive"sv?mcp::Mode::Interactive:mcp::Mode::ReadOnly;
        bridge=std::make_unique<mcp::Bridge>(mode,[](WidgetId id){
            return !(id>=515&&id<=517)&&id!=714&&id!=715;
        });
        break;
    }
#endif
    bool first = true;
    while (!windowShouldClose()) {
        pollEvents();
#ifdef NOVAGUI_MCP
        if(bridge)bridge->pump(app.ui.theme);
#endif
        float w, h;
        detail::logicalWindowSize(w, h);
        beginFrame();
        float dock=inspector&&w>=940&&h>=560?370.f:0.f;
        app.draw(w-dock,h);
        if(dock)inspector->draw(app.ui,{w-dock,0,dock,h},app.stats,9200);
        endFrame();
        app.stats = rendererStats();
        if (first && bench) {
            glFinish();
            std::cout << "startup_ms " << ms(start) << " graphics " << glGetString(GL_VERSION) << "\n";
            benchmark(app);
            break;
        }
        first = false;
    }
}
