#pragma once
#include "geometry.h"
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace tinygui::layout {
using Id = unsigned;
constexpr Id root = 0;
enum class Mode { Column, Row, Flex, Grid, Split, Tabs };
enum class Align { Start, Center, End, Stretch };
enum class Overflow { Clip, Scroll, Visible };
enum class Unit { Auto, Pixels, Percent, Weight };
struct Length {
    Unit unit = Unit::Auto;
    float value = 0;
    bool operator==(const Length &) const = default;
};
constexpr Length px(float n) {
    return {Unit::Pixels, n};
}
constexpr Length percent(float n) {
    return {Unit::Percent, n};
}
constexpr Length weight(float n = 1) {
    return {Unit::Weight, n};
}
struct Insets {
    float start = 0, top = 0, end = 0, bottom = 0;
    bool operator==(const Insets &) const = default;
};
constexpr Insets all(float n) {
    return {n, n, n, n};
}
struct Style {
    Mode mode = Mode::Column;
    Length width, height;
    float intrinsicWidth = 0, intrinsicHeight = 0;
    float minWidth = 0, minHeight = 0, maxWidth = 1e9f, maxHeight = 1e9f;
    Insets margin, padding;
    Align horizontal = Align::Stretch, vertical = Align::Stretch, justify = Align::Start;
    float gap = 0, grow = 0, shrink = 0, aspect = 0;
    unsigned columns = 1;
    bool absolute = false;
    float x = 0, y = 0;
    Overflow overflow = Overflow::Clip;
    bool operator==(const Style &) const = default;
};
struct State {
    float sidebar = 220, scroll = 0;
    unsigned tab = 0;
    bool trailing = false, collapsed = false;
    bool operator==(const State &) const = default;
};
struct Box {
    Point desired{};
    Rect bounds{}, clip{}, divider{};
    float maxScroll = 0, offset = 0;
    bool contains(float x, float y) const;
};
struct Range {
    size_t first, end;
};
Range visibleRows(float offset, float height, float pitch, size_t count);
class Tree {
    struct Node {
        std::uint64_t key;
        Style style;
        State state;
        Box box;
        std::vector<Id> children;
        bool measured = false;
        Id parent;
    };
    std::vector<Node> nodes;
    std::vector<Id> visible;
    Rect viewport{};
    LayoutDirection direction{};
    bool dirty = true;
    size_t activeScratch = 0, peakScratch = 0;
    Point measure(Id);
    void arrange(Id, Rect, Rect);
    void hide(Id);
    void invalidate(Id);

  public:
    explicit Tree(Style style = {});
    // Nonzero persistent keys must be unique.
    Id add(Id parent, Style style = {}, std::uint64_t key = 0);
    const Style &style(Id i) const { return nodes.at(i).style; }
    const State &state(Id i) const { return nodes.at(i).state; }
    const Box &operator[](Id i) const { return nodes.at(i).box; }
    void set(Id, Style);
    void update(Id, State);
    void scroll(Id, float delta);
    void dragDivider(Id, float pointerX);
    bool layout(Rect, LayoutDirection = LayoutDirection::LTR);
    std::span<const Id> painted() const { return visible; }
    size_t scratchBytes() const { return peakScratch; }
    size_t retainedBytes() const {
        size_t bytes = sizeof(*this) + nodes.capacity() * sizeof(Node) + visible.capacity() * sizeof(Id);
        for (auto &n : nodes)
            bytes += n.children.capacity() * sizeof(Id);
        return bytes;
    }
    std::string save() const;
    bool restore(std::string_view);
};
} // namespace tinygui::layout
