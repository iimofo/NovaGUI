#include "layout.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>

namespace tinygui::layout {
namespace {
float positive(float x) {
    return std::max(0.f, x);
}
float limited(float x, float lo, float hi) {
    return std::clamp(x, positive(lo), std::max(positive(lo), hi));
}
float alignOffset(Align a, float room) {
    return positive(room) * (a == Align::End ? 1.f : a == Align::Center ? .5f : 0.f);
}
Rect intersect(Rect a, Rect b) {
    float x = std::max(a.x, b.x), y = std::max(a.y, b.y);
    return {x, y, positive(std::min(a.x + a.width, b.x + b.width) - x),
            positive(std::min(a.y + a.height, b.y + b.height) - y)};
}
bool row(Mode m) {
    return m == Mode::Row || m == Mode::Flex || m == Mode::Split;
}
float resolve(Length l, float natural, float available, bool stretch) {
    switch (l.unit) {
    case Unit::Pixels:
        return l.value;
    case Unit::Percent:
        return available * l.value / 100;
    case Unit::Weight:
        return stretch ? available : 0;
    default:
        return stretch ? available : natural;
    }
}
void constrain(const Style &s, float &w, float &h) {
    w = limited(w, s.minWidth, s.maxWidth);
    h = limited(h, s.minHeight, s.maxHeight);
    if (s.aspect > 0) {
        if (s.width.unit == Unit::Auto && s.height.unit != Unit::Auto && s.height.unit != Unit::Weight)
            w = limited(h * s.aspect, s.minWidth, s.maxWidth);
        h = limited(w / s.aspect, s.minHeight, s.maxHeight);
        w = limited(h * s.aspect, s.minWidth, s.maxWidth);
    }
}
} // namespace
bool Box::contains(float x, float y) const {
    return x >= clip.x && x < clip.x + clip.width && y >= clip.y && y < clip.y + clip.height;
}
Range visibleRows(float offset, float height, float pitch, size_t count) {
    if (!(pitch > 0 && height > 0))
        return {};
    double start = positive(offset);
    return {size_t(std::min(double(count), std::floor(start / pitch))),
            size_t(std::min(double(count), std::ceil((start + height) / pitch)))};
}
Tree::Tree(Style s) {
    nodes.push_back({0, s, {}, {}, {}, false, root});
}
Id Tree::add(Id parent, Style s, std::uint64_t key) {
    if (key)
        for (auto &n : nodes)
            if (n.key == key)
                throw std::invalid_argument("duplicate layout key");
    Id i = static_cast<Id>(nodes.size());
    nodes.at(parent).children.push_back(i);
    nodes.push_back({key, s, {}, {}, {}, false, parent});
    invalidate(parent);
    return i;
}
void Tree::invalidate(Id i) {
    dirty = true;
    while (nodes[i].measured) {
        nodes[i].measured = false;
        if (!i)
            break;
        i = nodes[i].parent;
    }
}
void Tree::set(Id i, Style s) {
    auto &n = nodes.at(i);
    if (n.style == s)
        return;
    n.style = s;
    invalidate(i);
}
void Tree::update(Id i, State st) {
    auto &n = nodes.at(i);
    if (n.state == st)
        return;
    if (st.tab != n.state.tab || st.collapsed != n.state.collapsed || st.sidebar != n.state.sidebar)
        invalidate(i);
    dirty = true;
    n.state = st;
}
void Tree::scroll(Id i, float delta) {
    auto st = state(i);
    st.scroll = std::clamp(nodes[i].box.offset + delta, 0.f, nodes[i].box.maxScroll);
    update(i, st);
}
void Tree::dragDivider(Id i, float x) {
    auto st = state(i);
    auto b = nodes[i].box.bounds;
    auto &s = style(i);
    float lead = direction == LayoutDirection::RTL ? b.x + b.width - x : x - b.x;
    if (s.mode != Mode::Split || nodes[i].children.size() != 2)
        return;
    auto &side = style(nodes[i].children.front());
    float distance = st.trailing ? b.width - lead - s.padding.end : lead - s.padding.start;
    st.sidebar = limited(distance - positive(s.gap) / 2 - side.margin.start - side.margin.end, side.minWidth,
                         side.maxWidth);
    update(i, st);
}
Point Tree::measure(Id i) {
    auto &n = nodes[i];
    if (n.measured)
        return n.box.desired;
    auto &s = n.style;
    float w = 0, h = 0, rowHeight = 0;
    unsigned count = 0;
    for (unsigned j = 0; j < n.children.size(); ++j) {
        Id id = n.children[j];
        auto &c = style(id);
        if ((n.state.collapsed && j) || (s.mode == Mode::Tabs && j != n.state.tab))
            continue;
        auto p = measure(id);
        if (c.absolute)
            continue;
        float cw = p.x + c.margin.start + c.margin.end, ch = p.y + c.margin.top + c.margin.bottom;
        float gap = count++ ? positive(s.gap) : 0;
        if (row(s.mode)) {
            w += gap + (s.mode == Mode::Split && !j ? n.state.sidebar : cw);
            h = std::max(h, ch);
        } else {
            w = std::max(w, cw);
            if (s.mode == Mode::Grid) {
                if ((count - 1) % std::max(1u, s.columns) == 0) {
                    h += rowHeight + gap;
                    rowHeight = 0;
                }
                rowHeight = std::max(rowHeight, ch);
            } else
                h += gap + ch;
        }
    }
    if (s.mode == Mode::Grid && count) {
        unsigned cols = std::clamp(s.columns, 1u, count);
        w = w * cols + (cols - 1) * positive(s.gap);
        h += rowHeight;
    }
    w = s.width.unit == Unit::Pixels ? s.width.value
                                     : std::max(s.intrinsicWidth, w) + s.padding.start + s.padding.end;
    h = s.height.unit == Unit::Pixels ? s.height.value
                                      : std::max(s.intrinsicHeight, h) + s.padding.top + s.padding.bottom;
    constrain(s, w, h);
    n.measured = true;
    return n.box.desired = {w, h};
}
void Tree::hide(Id i) {
    auto &n = nodes[i];
    n.box.clip = n.box.bounds = n.box.divider = {};
    n.box.offset = n.box.maxScroll = 0;
    for (auto j : n.children)
        hide(j);
}
void Tree::arrange(Id i, Rect r, Rect inherited) {
    auto &n = nodes[i];
    auto &s = n.style;
    auto &b = n.box;
    b.bounds = r;
    b.clip = intersect(r, inherited);
    b.divider = {};
    if (b.clip.width > 0 && b.clip.height > 0)
        visible.push_back(i);
    auto pad = s.padding;
    float W = positive(r.width - pad.start - pad.end), H = positive(r.height - pad.top - pad.bottom);
    if (n.children.empty()) {
        b.maxScroll = s.overflow == Overflow::Scroll ? positive(s.intrinsicHeight - H) : 0;
        b.offset = std::clamp(n.state.scroll, 0.f, b.maxScroll);
        return;
    }
    Rect inner{leadingX(r.x, r.width, pad.start, W, direction), r.y + pad.top, W, H};
    auto clip = s.overflow == Overflow::Visible ? inherited : intersect(inner, inherited);
    bool across = row(s.mode), grid = s.mode == Mode::Grid, split = s.mode == Mode::Split;
    struct Item {
        Id id;
        float w, h, base, x = 0, y = 0;
    };
    std::vector<Item> items;
    items.reserve(n.children.size());
    auto scratch = items.capacity() * sizeof(Item);
    activeScratch += scratch;
    peakScratch = std::max(peakScratch, activeScratch);
    for (unsigned j = 0; j < n.children.size(); ++j) {
        Id id = n.children[j];
        if ((n.state.collapsed && j) || (s.mode == Mode::Tabs && j != n.state.tab)) {
            hide(id);
            continue;
        }
        auto &c = style(id);
        if (c.absolute)
            continue;
        auto p = nodes[id].box.desired;
        auto m = c.margin;
        float w =
            resolve(c.width, p.x, W,
                    !across && !grid && (c.horizontal == Align::Stretch || c.width.unit == Unit::Weight));
        float h = resolve(c.height, p.y, H,
                          across && (c.vertical == Align::Stretch || c.height.unit == Unit::Weight));
        if (!across && (c.width.unit == Unit::Auto || c.width.unit == Unit::Weight) &&
            c.horizontal == Align::Stretch)
            w -= m.start + m.end;
        if (across && (c.height.unit == Unit::Auto || c.height.unit == Unit::Weight) &&
            c.vertical == Align::Stretch)
            h -= m.top + m.bottom;
        constrain(c, w, h);
        items.push_back({id, w, h, across ? w : h});
    }
    float gap = positive(s.gap);
    if (split && items.size() == 2) {
        auto &a = items[0];
        auto &d = items[1];
        auto &sa = style(a.id);
        auto &sd = style(d.id);
        float space = positive(W - gap - sa.margin.start - sa.margin.end - sd.margin.start - sd.margin.end);
        a.w = limited(n.state.sidebar, sa.minWidth, std::min(sa.maxWidth, space - sd.minWidth));
        d.w = limited(space - a.w, sd.minWidth, sd.maxWidth);
        if (n.state.trailing)
            std::swap(a, d);
        float start = a.w + style(a.id).margin.start + style(a.id).margin.end;
        b.divider = intersect({leadingX(inner.x, W, start, gap, direction), inner.y, gap, H}, clip);
    }
    float free = across ? W : H;
    if (!items.empty())
        free -= gap * (items.size() - 1);
    for (auto &t : items) {
        auto m = style(t.id).margin;
        free -= across ? t.w + m.start + m.end : t.h + m.top + m.bottom;
    }
    // Redistribute residual space after a child reaches a bound.
    if (!grid && !split) {
        bool grow = free > 0;
        auto factor = [&](const Item &t) {
            auto &c = style(t.id);
            auto l = across ? c.width : c.height;
            float size = across ? t.w : t.h;
            if (grow)
                return size >= (across ? c.maxWidth : c.maxHeight)
                           ? 0.f
                           : positive(l.unit == Unit::Weight ? l.value : c.grow);
            return size <= (across ? c.minWidth : c.minHeight) ? 0.f : positive(c.shrink) * t.base;
        };
        for (size_t pass = 0; pass < items.size() && std::abs(free) > .001f; ++pass) {
            float total = 0;
            for (auto &t : items)
                total += factor(t);
            if (!total)
                break;
            float share = free / total, used = 0;
            for (auto &t : items) {
                auto &c = style(t.id);
                float &size = across ? t.w : t.h;
                float old = size;
                size = limited(old + share * factor(t), across ? c.minWidth : c.minHeight,
                               across ? c.maxWidth : c.maxHeight);
                used += size - old;
            }
            free -= used;
            if (std::abs(used) < .001f || grow != (free > 0))
                break;
        }
    }
    float cursor = alignOffset(s.justify, free), extent = s.intrinsicHeight;
    unsigned cols = std::clamp(s.columns, 1u, std::max(1u, unsigned(items.size())));
    float cell = positive((W - gap * (cols - 1)) / cols), line = 0;
    if (grid) {
        cursor = 0;
        for (auto &t : items) {
            auto &c = style(t.id);
            cell = std::max(cell, c.minWidth + c.margin.start + c.margin.end);
        }
    }
    for (size_t j = 0; j < items.size(); ++j) {
        auto &t = items[j];
        auto &c = style(t.id);
        auto m = c.margin;
        if (grid) {
            if (j && j % cols == 0) {
                cursor += line + gap;
                line = 0;
            }
            float room = positive(cell - m.start - m.end);
            t.w = std::min(room,
                           resolve(c.width, nodes[t.id].box.desired.x, room, c.horizontal == Align::Stretch));
            constrain(c, t.w, t.h);
            // A fixed height and ratio cannot force a cell into the next track.
            if (t.w > room) {
                t.w = room;
                if (c.aspect > 0)
                    t.h = limited(room / c.aspect, c.minHeight, c.maxHeight);
            }
            t.x = (j % cols) * (cell + gap) + m.start + alignOffset(c.horizontal, room - t.w);
            t.y = cursor + m.top;
            line = std::max(line, t.h + m.top + m.bottom);
        } else if (across) {
            if (c.aspect > 0)
                t.h = limited(t.w / c.aspect, c.minHeight, c.maxHeight);
            t.x = cursor + m.start;
            t.y = m.top + alignOffset(c.vertical, H - t.h - m.top - m.bottom);
            cursor += m.start + t.w + m.end + gap;
        } else {
            if (c.aspect > 0)
                t.w = limited(t.h * c.aspect, c.minWidth, c.maxWidth);
            t.x = m.start + alignOffset(c.horizontal, W - t.w - m.start - m.end);
            t.y = cursor + m.top;
            cursor += m.top + t.h + m.bottom + gap;
        }
        extent = std::max(extent, t.y + c.y + t.h + m.bottom);
    }
    for (Id id : n.children) {
        auto &c = style(id);
        if (!c.absolute)
            continue;
        if ((n.state.collapsed && id != n.children.front()) ||
            (s.mode == Mode::Tabs && (n.state.tab >= n.children.size() || id != n.children[n.state.tab])))
            continue;
        auto p = nodes[id].box.desired;
        float w = resolve(c.width, p.x, W, false), h = resolve(c.height, p.y, H, false);
        constrain(c, w, h);
        items.push_back({id, w, h, w, c.margin.start, c.margin.top});
        extent = std::max(extent, c.margin.top + c.y + h + c.margin.bottom);
    }
    b.maxScroll = s.overflow == Overflow::Scroll ? positive(extent - H) : 0;
    b.offset = std::clamp(n.state.scroll, 0.f, b.maxScroll);
    for (auto &t : items) {
        auto &c = style(t.id);
        Rect child{leadingX(inner.x, W, t.x + c.x, t.w, direction), inner.y + t.y + c.y - b.offset, t.w, t.h};
        arrange(t.id, child, clip);
    }
    activeScratch -= scratch;
}
bool Tree::layout(Rect v, LayoutDirection dir) {
    if (!dirty && dir == direction && v.x == viewport.x && v.y == viewport.y && v.width == viewport.width &&
        v.height == viewport.height)
        return false;
    viewport = v;
    direction = dir;
    activeScratch = peakScratch = 0;
    visible.clear();
    measure(root);
    arrange(root, v, v);
    dirty = false;
    return true;
}
std::string Tree::save() const {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "NovaLayout1\n" << std::setprecision(9);
    for (auto &n : nodes)
        if (n.key) {
            auto st = n.state;
            out << n.key << ' ' << st.sidebar << ' ' << st.scroll << ' ' << st.tab << ' ' << st.trailing
                << ' ' << st.collapsed << '\n';
        }
    return out.str();
}
bool Tree::restore(std::string_view data) {
    std::istringstream in{std::string(data)};
    in.imbue(std::locale::classic());
    std::string tag;
    if (!(in >> tag) || tag != "NovaLayout1")
        return false;
    std::map<std::uint64_t, State> states;
    while (!(in >> std::ws).eof()) {
        std::uint64_t key;
        State st;
        if (!(in >> key >> st.sidebar >> st.scroll >> st.tab >> st.trailing >> st.collapsed) || !key ||
            !std::isfinite(st.sidebar) || !std::isfinite(st.scroll) || st.sidebar < 0 || st.scroll < 0 ||
            !states.emplace(key, st).second)
            return false;
    }
    for (auto &n : nodes)
        if (auto it = states.find(n.key);
            it != states.end() && n.style.mode == Mode::Tabs && it->second.tab >= n.children.size())
            return false;
    for (Id i = 0; i < nodes.size(); ++i)
        if (auto it = states.find(nodes[i].key); it != states.end())
            update(i, it->second);
    return true;
}
} // namespace tinygui::layout
