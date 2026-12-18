namespace sem {
inline Node *expose(Id id, Rect r, std::string_view role, std::string_view name,
                    unsigned actions = Focus | Invoke, bool disabled = false, bool selected = false,
                    std::string_view value = {}, bool sensitive = false, Id owner = 0) {
    auto &s = session;
    if (!s.frame)
        return nullptr;
    auto &router = ctx.inputRouter;
    Node n;
    n.id = id;
    n.owner = owner ? owner : id;
    n.parent = s.parent;
    n.bounds = r;
    n.clip = detail::clippedHit(r);
    n.type = n.role = role;
    n.name = name;
    n.actions = actions;
    if (auto it = s.labels.find(id); it != s.labels.end()) {
        if (!it->second.name.empty())
            n.name = it->second.name;
        n.description = it->second.description;
        sensitive |= it->second.sensitive;
    }
    n.sensitive = sensitive;
    if (!sensitive)
        n.value = value;
    n.enabled = !disabled;
    n.selected = selected;
    n.blocked = !router.permitted(router.layer, n.owner) || (router.capture && router.capture != n.owner);
    n.focused = router.focus == id && !n.blocked;
    auto *node = s.frame->add(std::move(n));
    if (node && s.request.id == id && s.request.action == Focus && !s.request.consumed &&
        node->allowed(Focus)) {
        router.pointerFocus = false;
        router.focus = node->owner;
        node->focused = true;
        s.request.consumed = true;
    }
    return node;
}
inline bool take(Id id, Action action) {
    auto &s = session;
    auto &q = s.request;
    if (!s.frame || q.consumed || q.id != id || q.action != action)
        return false;
    auto *n = s.frame->find(id);
    if (!n || !n->allowed(action))
        return false;
    if (action != Scroll)
        ctx.inputRouter.focus = n->owner;
    q.consumed = true;
    return true;
}
inline void begin() {
    if (!session.enabled)
        return;
    float w, h, x, y;
    int left, top;
    detail::logicalWindowSize(w, h);
    detail::windowCoordinateScale(x, y);
    glfwGetWindowPos(ctx.window, &left, &top);
    session.begin({0, 0, w, h}, {float(left), float(top)}, {x, y});
}
} // namespace sem

namespace sem {
inline Node *edit(Id id) {
    auto &s = session;
    return s.frame && s.frame->find(id) ? &s.frame->nodes[s.frame->index.at(id)] : nullptr;
}
inline void range(Id id, Rect r, std::string_view name, float &v, float lo, float hi, bool disabled) {
    if (auto *n = expose(id, r, "slider", name, Focus | Set, disabled)) {
        n->min = lo;
        n->max = hi;
        n->number = v;
        if (!n->sensitive) n->value = std::to_string(v);
        if (session.request.number >= lo && session.request.number <= hi && take(id, Set))
            v = float(session.request.number);
    }
}
} // namespace sem
