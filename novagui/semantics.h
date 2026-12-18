#pragma once
#include "geometry.h"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace tinygui::sem {
using Id = std::uint64_t;
constexpr Id root = ~Id{};
enum Action : unsigned {
    None = 0,
    Focus = 1,
    Invoke = 2,
    Set = 4,
    Type = 8,
    Scroll = 16,
    Select = 32,
    Expand = 64
};
struct Node {
    Id id = 0, parent = 0, owner = 0;
    std::vector<Id> children;
    std::string role, type, name, description, value;
    Rect bounds{}, clip{}, screen{};
    unsigned actions = 0;
    bool visible = false, clipped = false, enabled = true, blocked = false, focused = false, selected = false,
         expanded = false, sensitive = false;
    bool multiple = false;
    float min = 0, max = 0, number = 0;
    size_t rows = 0, columns = 0, row = 0, column = 0;
    float padding = 0, margin = 0;
    void redact() {
        value.clear();
        description.clear();
        min = max = number = 0;
        selected = expanded = false;
        actions &= Focus;
    }
    bool allowed(Action a) const {
        return visible && enabled && !blocked && (actions & a) && (!sensitive || a == Focus);
    }
};
struct Tree {
    std::vector<Node> nodes;
    std::unordered_map<Id, size_t> index;
    Point origin{}, scale{1, 1};
    size_t duplicates = 0;
    const Node *find(Id id) const {
        auto it = index.find(id);
        return it == index.end() ? nullptr : &nodes[it->second];
    }
    Node *add(Node n) {
        if (!n.id || n.parent == n.id || !index.emplace(n.id, nodes.size()).second) {
            ++duplicates;
            return nullptr;
        }
        if (auto it = index.find(n.parent); it != index.end()) {
            auto &parent = nodes[it->second];
            parent.children.push_back(n.id);
            if (parent.sensitive) {
                n.sensitive = true;
                n.name = n.role;
            }
        }
        if (n.sensitive)
            n.redact();
        auto r = n.bounds, c = n.clip;
        n.screen = {origin.x + r.x * scale.x, origin.y + r.y * scale.y, r.width * scale.x,
                    r.height * scale.y};
        n.visible = c.width > 0 && c.height > 0;
        n.clipped = !n.visible || c.width + 0.001f < r.width || c.height + 0.001f < r.height;
        nodes.push_back(std::move(n));
        return &nodes.back();
    }
};
struct Request {
    Id id = 0;
    Action action = None;
    std::string text{};
    double number = 0;
    bool consumed = false;
};
struct Label {
    std::string name, description;
    bool sensitive = false;
};
struct Session {
    bool enabled = false;
    std::unordered_map<Id, Label> labels;
    std::shared_ptr<Tree> frame;
    std::shared_ptr<const Tree> snapshot;
    Id parent = root;
    Request request;
    std::string title = "NovaGUI";
    void begin(Rect viewport, Point origin, Point scale) {
        if (!enabled)
            return;
        frame = std::make_shared<Tree>();
        frame->nodes.reserve(snapshot ? snapshot->nodes.size() + 8 : 128);
        frame->index.reserve(frame->nodes.capacity());
        frame->origin = origin;
        frame->scale = scale;
        parent = root;
        Node n;
        n.id = root;
        n.type = n.role = "window";
        n.name = title;
        n.bounds = n.clip = viewport;
        frame->add(std::move(n));
    }
    void finish() {
        if (!frame)
            return;
        // Widgets can populate range and selection fields after insertion.
        for (auto &node : frame->nodes)
            if (node.sensitive)
                node.redact();
        snapshot = std::move(frame);
    }
};
inline Session session;
struct Group {
    Id previous = session.parent;
    explicit Group(Id id) {
        if (session.frame && session.frame->find(id))
            session.parent = id;
    }
    ~Group() { session.parent = previous; }
    Group(const Group &) = delete;
};
} // namespace tinygui::sem
