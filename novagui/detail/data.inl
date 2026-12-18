float wheel(Rect r) {
    auto &router = ctx.inputRouter;
    float delta = 0;
    if (router.permitted(router.layer)) {
        for (auto &e : router.frame)
            if (!e.consumed && e.kind == detail::EventKind::Scroll &&
                detail::hit(detail::clippedHit(r), e.x, e.y)) {
                delta += e.scrollY;
                e.consumed = true;
            }
    }
    return delta;
}
bool table(WidgetId id, Rect r, const Model &m, Table &t, std::string_view query = {}, State s = {},
           bool header = true, AsyncQuery *async = nullptr) {
    int n = m.headers.size();
    if (!n || r.width <= 0 || r.height < 40)
        return false;
    Clip clip(r);
    fill(r, theme.surface);
    float pitch = std::max(32.f, theme.body + 18), head = header ? pitch + 4 : 0;
    if (t.widths.size() != size_t(n))
        t.widths.assign(n, 1.f / n);
    auto *tableNode = sem::expose(id, r, header ? "table" : "list", header ? "Data table" : "List",
                                  sem::Focus | sem::Scroll, s.disabled);
    if (tableNode) {
        tableNode->multiple = t.multiple;
        tableNode->columns = n;
        tableNode->rows = m.rows;
    }
    sem::Group group(id);
    float start = 0;
    if (header)
        for (int i = 0; i < n; ++i) {
            float w = t.widths[i] * r.width;
            auto box = slice({r.x, r.y, r.width, head}, start, w - 6);
            auto child = part(id, 2 * i);
            if (button(child, box, m.headers[i], Variant::Standard,
                       t.column == i ? (t.descending ? Icon::Down : Icon::Next) : Icon::None, s))
                t.sort(i);
            if (auto *node = sem::edit(child)) {
                node->role = "columnheader";
                node->column = i;
                if (t.column == i)
                    node->value = t.descending ? "descending" : "ascending";
            }
            if (i < n - 1) {
                auto grip = slice({r.x, r.y, r.width, head}, start + w - 6, 6);
                auto grab = part(id, 2 * i + 1);
                auto h = interact(grab, grip, s.disabled);
                float total = t.widths[i] + t.widths[i + 1], limit = std::min(total / 2, 60 / r.width);
                if (!s.disabled && (h.held || h.focused)) {
                    float f = h.held ? ((rtl() ? r.x + r.width - ctx.mouseX : ctx.mouseX - r.x) - start + 3) /
                                           r.width
                                     : t.widths[i] + step(grab) * .02f;
                    t.widths[i] = std::clamp(f, limit, total - limit);
                    t.widths[i + 1] = total - t.widths[i];
                }
                fill(inset(grip, 2), h.hover || showFocus(h.focused) ? theme.accent : theme.line);
            }
            start += w;
        }
    if (async)
        async->refresh(t, m, query);
    else
        t.refresh(m, query);
    Rect body{r.x, r.y + head, r.width, std::max(0.f, r.height - head)};
    Clip rows(body);
    detail::InputEvent e{};
    auto h = interact(id, body, s.disabled, &e);
    bool changed = false;
    if (!s.disabled)
        t.scroll -= wheel(body) * pitch * 3;
    if (sem::take(id, sem::Scroll))
        t.scroll += float(sem::session.request.number);
    if (auto *node = sem::edit(id)) {
        node->rows = t.count();
        node->number = t.scroll;
        node->max = std::max(0.f, t.count() * pitch - body.height);
    }
    if (t.count() && h.focused) {
        auto index = t.cursor;
        int d = step(id);
        int page = std::max(1, int(body.height / pitch));
        d += page * (key(id, GLFW_KEY_PAGE_DOWN) - key(id, GLFW_KEY_PAGE_UP));
        if (d)
            index = size_t(std::clamp<long long>(static_cast<long long>(index) + d, 0, t.count() - 1));
        if (key(id, GLFW_KEY_HOME))
            index = 0;
        if (key(id, GLFW_KEY_END))
            index = t.count() - 1;
        if (index != t.cursor) {
            int mods = 0;
            for (const auto &event : ctx.inputRouter.frame)
                if (event.target == id && event.kind == detail::EventKind::Key)
                    mods = event.modifiers;
            if (mods & GLFW_MOD_CONTROL)
                t.cursor = index;
            else
                t.select(index, (mods & GLFW_MOD_SHIFT) != 0, (mods & GLFW_MOD_SHIFT) != 0);
            changed = true;
            t.scroll = std::clamp(t.scroll, std::max(0.f, (index + 1) * pitch - body.height),
                                  std::max(index * pitch, (index + 1) * pitch - body.height));
        }
    }
    t.scroll = std::clamp(t.scroll, 0.f, std::max(0.f, t.count() * pitch - body.height));
    if (h.activated && t.count()) {
        bool mouse = e.kind == detail::EventKind::Press;
        auto index = mouse ? size_t((e.y - body.y + t.scroll) / pitch) : t.cursor;
        if (index < t.count()) {
            t.select(index, !mouse || (e.modifiers & GLFW_MOD_CONTROL), e.modifiers & GLFW_MOD_SHIFT);
            changed = true;
        }
    }
    auto range = layout::visibleRows(t.scroll, body.height, pitch, t.count());
    t.visible = range.end - range.first;
    for (size_t j = range.first; j < range.end; ++j) {
        auto row = t.row(j);
        Rect line{body.x, body.y + (j * pitch - t.scroll), body.width, pitch};
        auto rowId = part(id, 10000 + row);
        if (sem::session.frame) {
            if (auto *node = sem::expose(rowId, line, "row", m.cell(row, 0), sem::Invoke | sem::Select,
                                         s.disabled, t.selection.contains(row), {}, false, id)) {
                node->row = j;
                if (sem::take(rowId, sem::Invoke)) {
                    t.select(j);
                    changed = true;
                } else if (sem::take(rowId, sem::Select)) {
                    if (sem::session.request.number < 0)
                        t.selection.erase(row);
                    else
                        t.selection.insert(row);
                    changed = true;
                }
            }
        }
        sem::Group rowGroup(rowId);
        bool selected = t.selection.contains(row);
        if (selected || detail::widgetHovered(id, line))
            fill(line, mix(theme.surface, theme.accent, selected ? .2f : .08f), 3);
        if (showFocus(h.focused) && j == t.cursor)
            outline(line, theme.accent);
        float x = 0;
        for (int c = 0; c < n; ++c) {
            float width = t.widths[c] * r.width;
            auto data = m.cell(row, c);
            if (header && sem::session.frame)
                if (auto *node = sem::expose(part(rowId, c), slice(line, x, width), "cell", m.headers[c],
                                             sem::None, s.disabled, false, data)) {
                    node->row = j;
                    node->column = c;
                }
            text(slice(line, x + 10, width - 20), data, s.disabled ? theme.muted : theme.ink, theme.normal());
            x += width;
        }
        fill({line.x, line.y + pitch - 1, line.width, 1}, theme.line, 0);
    }
    if (!t.count())
        text(body, "No results", theme.muted, theme.normal(), true);
    if (t.count() * pitch > body.height) {
        float thumb = std::min(body.height, std::max(20.f, body.height * body.height / (t.count() * pitch)));
        auto bar = slice(body, body.width - 4, 4);
        bar.y += t.scroll / (t.count() * pitch - body.height) * (body.height - thumb);
        bar.height = thumb;
        fill(bar, theme.muted);
    }
    ring(body, h, s);
    return changed;
}
bool listView(WidgetId id, Rect r, Names items, Table &t, State s = {}) {
    static constexpr std::string_view names[] = {"Item"};
    Model m{items.size(), names, [&](size_t i, size_t) { return items[i]; }};
    m.identity = items.data();
    return table(id, r, m, t, {}, s, false);
}
bool treeView(WidgetId id, Rect r, std::span<const TreeNode> nodes, TreeView &t, State s = {}) {
    sem::expose(id, r, "tree", "Tree", sem::Scroll, s.disabled);
    sem::Group group(id);
    if (sem::take(id, sem::Scroll))
        t.list.scroll += sem::session.request.number;
    t.indices.clear();
    unsigned depth = 0;
    for (size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].depth > depth)
            continue;
        t.indices.push_back(i);
        depth = nodes[i].depth + t.expanded.contains(i);
    }
    float pitch = std::max(32.f, theme.body + 18);
    t.list.scroll = std::clamp(t.list.scroll - (s.disabled ? 0 : wheel(r) * pitch * 3), 0.f,
                               std::max(0.f, t.indices.size() * pitch - r.height));
    auto range = layout::visibleRows(t.list.scroll, r.height, pitch, t.indices.size());
    bool changed = false;
    Clip clip(r);
    for (size_t j = range.first; j < range.end; ++j) {
        auto i = t.indices[j];
        auto child = part(id, i);
        Rect row{r.x, r.y + (j * pitch - t.list.scroll), r.width, pitch};
        bool branch = i + 1 < nodes.size() && nodes[i + 1].depth > nodes[i].depth;
        bool expanded = t.expanded.contains(i);
        float indent = nodes[i].depth * 18;
        auto area = slice(row, indent, row.width - indent);
        auto h = interact(child, area, s.disabled);
        if (auto *node = sem::expose(child, area, "treeitem", nodes[i].label, sem::Focus | sem::Invoke,
                                     s.disabled, t.list.selection.contains(i))) {
            node->expanded = expanded;
            node->type = branch ? "branch" : "leaf";
            h.activated |= sem::take(child, sem::Invoke);
        }
        if (h.hover || t.list.selection.contains(i))
            fill(area, mix(theme.surface, theme.accent, .13f));
        icon(slice(area, 0, 24), branch ? (expanded ? Icon::Down : Icon::Next) : Icon::None, theme.accent);
        text(slice(area, 26, area.width - 26), nodes[i].label, s.disabled ? theme.muted : theme.ink,
             theme.normal());
        ring(area, h, s);
        if (!s.disabled) {
            int dy = key(child, GLFW_KEY_DOWN) - key(child, GLFW_KEY_UP);
            if (dy) {
                auto next =
                    size_t(std::clamp<long long>(static_cast<long long>(j) + dy, 0, t.indices.size() - 1));
                focusWidget(part(id, t.indices[next]));
                t.list.scroll = std::clamp(t.list.scroll, std::max(0.f, (next + 1) * pitch - r.height),
                                           std::max(next * pitch, (next + 1) * pitch - r.height));
            }
            bool expand = key(child, rtl() ? GLFW_KEY_LEFT : GLFW_KEY_RIGHT);
            bool collapse = key(child, rtl() ? GLFW_KEY_RIGHT : GLFW_KEY_LEFT);
            if (h.activated || expand || collapse) {
                t.list.selection = {i};
                if (branch) {
                    if (expand || (h.activated && !expanded))
                        t.expanded.insert(i);
                    else
                        t.expanded.erase(i);
                }
                changed = true;
            }
        }
    }
    return changed;
}
struct Property {
    std::string_view name;
    std::function<void(Rect)> editor;
};
void inspector(Rect r, std::span<const Property> properties) {
    Clip clip(r);
    float h = r.height / std::max<size_t>(1, properties.size());
    for (auto &p : properties) {
        Rect row{r.x, r.y, r.width, h};
        text(slice(row, 0, r.width * .36f), p.name, theme.muted, theme.normal());
        p.editor(slice(row, r.width * .36f, r.width * .64f));
        r.y += h;
    }
}
void progress(Rect r, float value) {
    fill(r, theme.control);
    if (value >= 0)
        fill(slice(r, 0, r.width * std::clamp(value, 0.f, 1.f)), theme.accent);
    else
        fill(slice(r, (theme.reducedMotion ? .5f : .5f + .5f * float(std::sin(now * 3))) * r.width * .7f,
                   r.width * .3f),
             theme.accent);
}
void spinner(Rect r) {
    float radius = std::min(r.width, r.height) * .38f;
    for (int j = 0; j < 10; ++j) {
        double a = j * .62831853 + (theme.reducedMotion ? 0 : now * 5);
        drawCircle(r.x + r.width / 2 + radius * std::cos(a), r.y + r.height / 2 + radius * std::sin(a),
                   radius * .14f, fade(theme.accent, (j + 1) * .1f));
    }
}
void skeleton(Rect r) {
    fill(r, mix(theme.control, theme.line, theme.reducedMotion ? .5f : .5f + .4f * std::sin(float(now * 4))));
}
