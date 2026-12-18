Rect floating(Rect anchor, float width, float height) const {
    float w, h;
    detail::logicalWindowSize(w, h);
    width = std::min(width, w);
    height = std::min(height, h);
    float x = rtl() ? anchor.x + anchor.width - width : anchor.x;
    float y = anchor.y + anchor.height + 4;
    if (y + height > h)
        y = anchor.y - height - 4;
    return {std::clamp(x, 0.f, w - width), std::clamp(y, 0.f, h - height), width, height};
}
void tooltip(Rect anchor, std::string_view message, WidgetId owner = 0) {
    if (!detail::widgetHovered(owner, anchor) && (!owner || focusedWidget() != owner))
        return;
    if (ctx.inputRouter.priority != ctx.inputRouter.layer)
        return;
    auto r = floating(anchor, measureText(message, theme.small()).width + 24, 32);
    Overlay scope;
    fill(r, theme.ink);
    text(r, message, theme.surface, theme.small(), true);
}
int menu(WidgetId id, Rect anchor, Names names, MenuState &m, State s = {},
         std::set<int> *multiple = nullptr) {
    auto &router = ctx.inputRouter;
    if (router.popup != id)
        return -1;
    if (s.disabled || names.empty()) {
        router.closePopup();
        return -1;
    }
    if (router.priority != detail::InputLayer::Popup)
        return -1;
    router.popupSeen = true;
    Overlay layer;
    sem::Group optionsGroup(id);
    if(auto*n=sem::edit(id);n&&n->role=="combobox"){
        n->blocked=false;
        if(sem::take(id,sem::Invoke)){router.closePopup();return -1;}
    }
    int n = names.size(), rows = std::min(8, n);
    auto box = floating(anchor, std::max(160.f, anchor.width), rows * 34.f + 8);
    detail::registerWidget(id, box);
    if (detail::overlayKey(GLFW_KEY_ESCAPE) || detail::anyPressOutside(box)) {
        router.closePopup();
        return -1;
    }
    m.cursor = std::clamp(m.cursor + step(id), 0, n - 1);
    for (auto &e : router.frame)
        if (!e.consumed && e.kind == detail::EventKind::Scroll && detail::hit(box, e.x, e.y)) {
            m.cursor = std::clamp(m.cursor - int(e.scrollY), 0, n - 1);
            e.consumed = true;
        }
    m.first = std::clamp(m.first, std::max(0, m.cursor - rows + 1), std::min(m.cursor, n - rows));
    card(box);
    int chosen = detail::activationKey(id) ? m.cursor : -1;
    for (int j = 0; j < rows; ++j) {
        int i = m.first + j;
        Rect r{box.x + 4, box.y + 4 + j * 34, box.width - 8, 34};
        auto item=part(id,10000+i);
        sem::expose(item,r,"menuitem",names[i],sem::Invoke,false,multiple?multiple->contains(i):m.cursor==i,{},false,id);
        if (sem::take(item,sem::Invoke)||detail::takePress(id, r))
            chosen = i;
        if (m.cursor == i || detail::widgetHovered(id, r))
            fill(r, mix(theme.surface, theme.accent, .16f));
        text(slice(r, 10, r.width - 38), names[i], theme.ink, theme.normal());
        if (multiple && multiple->contains(i))
            icon(slice(r, r.width - 26, 24), Icon::Check, theme.accent);
    }
    if (chosen >= 0) {
        m.cursor = chosen;
        if (multiple) {
            if (!multiple->erase(chosen))
                multiple->insert(chosen);
        } else
            router.closePopup();
    }
    return chosen;
}
int dropdown(WidgetId id, Rect r, std::string_view title, Names items, MenuState &m, State s = {},
             std::set<int> *multiple = nullptr) {
    if (button(id, r, title, Variant::Standard, Icon::Down, s) && !items.empty())
        ctx.inputRouter.openPopup(id);
    if(auto*n=sem::edit(id)){
        n->type=n->role="combobox";n->expanded=ctx.inputRouter.popup==id;
        if (!n->sensitive) n->value=title;
    }
    return menu(id, r, items, m, s, multiple);
}
bool comboBox(WidgetId id, Rect r, Names items, int &selected, MenuState &m, State s = {}) {
    if (ctx.inputRouter.popup != id)
        m.cursor = std::max(0, selected);
    int i = dropdown(id, r, selected >= 0 && selected < int(items.size()) ? items[selected] : "Select", items,
                     m, s);
    if (i < 0 || selected == i)
        return false;
    selected = i;
    return true;
}
bool multiSelect(WidgetId id, Rect r, Names items, std::set<int> &selected, MenuState &m, State s = {}) {
    return dropdown(id, r, std::to_string(selected.size()) + " selected", items, m, s, &selected) >= 0;
}
int contextMenu(WidgetId id, Rect r, Names actions, MenuState &m, State s = {}) {
    auto &router = ctx.inputRouter;
    if (!s.disabled && router.permitted(router.layer, id)) {
        detail::registerWidget(id, r);
        if (key(id, GLFW_KEY_MENU) || key(id, GLFW_KEY_F10)) {
            m.anchor = {r.x, r.y};
            router.openPopup(id);
        }
        for (auto &e : router.frame)
            if (!e.consumed && e.kind == detail::EventKind::Context &&
                detail::hit(detail::clippedHit(r), e.x, e.y)) {
                m.anchor = {e.x, e.y};
                router.openPopup(id);
                e.consumed = true;
            }
        if (showFocus(focusedWidget() == id))
            outline(r, theme.accent);
    }
    return menu(id, {m.anchor.x, m.anchor.y, 0, 0}, actions, m, s);
}
int splitButton(WidgetId id, Rect r, std::string_view title, Names names, MenuState &m, State s = {}) {
    if (button(part(id, 0), slice(r, 0, r.width - 40), title, Variant::Primary, Icon::None, s))
        return 0;
    int action = dropdown(id, slice(r, r.width - 38, 38), "", names, m, s);
    return action < 0 ? -1 : action + 1;
}
int bar(WidgetId id, Rect r, Names names, int active = -1, bool vertical = false, State s = {},
        Icon glyph = Icon::None) {
    sem::expose(id,r,vertical?"navigation":"toolbar",vertical?"Navigation":"Toolbar",sem::None,s.disabled);
    sem::Group group(id);
    int result = -1, n = names.size();
    for (int i = 0; i < n; ++i) {
        Rect box = vertical ? Rect{r.x, r.y + i * r.height / n, r.width, r.height / n - 3}
                            : cell(r, i, n, theme.spacing * .4f);
        auto child = vertical?widgetId(names[i],id):part(id, i);
        if (button(child, box, names[i], Variant::Quiet, glyph, {s.disabled, i == active}))
            result = i;
        if(vertical)if(auto*n=sem::edit(child))n->role="navitem";
        if (!s.disabled)
            if (int d = step(child)) {
                result = (i + d + n) % n;
                focusWidget(vertical?widgetId(names[result],id):part(id,result));
            }
    }
    return result;
}
int sidebar(WidgetId id, Rect r, Names names, int active, State s = {}) {
    return bar(id, r, names, active, true, s);
}
int toolbar(WidgetId id, Rect r, Names names, State s = {}) {
    card(r, false);
    return bar(id, inset(r, 3), names, -1, false, s);
}
int breadcrumbs(WidgetId id, Rect r, Names names, State s = {}) {
    return bar(id, r, names, -1, false, s, Icon::Next);
}
void statusBar(Rect r, std::string_view message) {
    fill(r, theme.control);
    caption(slice(r, theme.padding, r.width - 2 * theme.padding), message);
}
struct Tabs {
    int active = 0;
    int close = -1;
};
void tabBar(WidgetId id, Rect r, Names names, Tabs &t, bool closable = true, State s = {}) {
    sem::expose(id,r,"tablist","Tabs",sem::None,s.disabled);
    sem::Group group(id);
    t.close = -1;
    int n = names.size();
    for (int i = 0; i < n; ++i) {
        auto box = cell(r, i, n, 4);
        auto child = part(id, i);
        auto tab = slice(box, 0, box.width - (closable ? 28 : 0));
        if (button(child, tab, names[i], Variant::Quiet, Icon::None, {s.disabled, i == t.active}))
            t.active = i;
        if(auto*n=sem::edit(child))n->role="tab";
        if (!s.disabled)
            if (int d = step(child)) {
                t.active = (i + d + n) % n;
                focusWidget(part(id, t.active));
            }
        if (closable && (iconButton(part(child, 0), slice(box, box.width - 28, 28), Icon::Close, s) ||
                         (!s.disabled && key(child, GLFW_KEY_DELETE))))
            t.close = i;
    }
}
bool pagination(WidgetId id, Rect r, int &page, int count, State s = {}) {
    int old = page;
    if (iconButton(part(id, 0), slice(r, 0, 36), Icon::Back, {s.disabled || page <= 0}))
        --page;
    if (iconButton(part(id, 1), slice(r, r.width - 36, 36), Icon::Next, {s.disabled || page + 1 >= count}))
        ++page;
    text(slice(r, 36, r.width - 72), std::to_string(count ? page + 1 : 0) + " / " + std::to_string(count),
         theme.ink, theme.normal(), true);
    return old != page;
}
float accordion(WidgetId id, Rect header, std::string_view label, bool &open, float height,
                const std::function<void(Rect)> &draw, State s = {}) {
    if (button(id, header, label, Variant::Standard, open ? Icon::Down : Icon::Next, s))
        open = !open;
    if(auto*n=sem::edit(id)){n->role="accordion";n->expanded=open;}
    sem::Group section(id);
    float h = height * animate(part(id, 99), open);
    Rect body{header.x, header.y + header.height, header.width, h};
    if (h > 0) {
        Clip clip(body);
        draw(body);
    }
    return h;
}
void banner(Rect r, std::string_view message, bool error = false, float alpha = 1) {
    auto c = error ? theme.error : theme.success;
    fill(r, fade(mix(theme.surface, c, .12f), alpha));
    outline(r, fade(c, alpha));
    text(slice(r, theme.padding, r.width - 2 * theme.padding), message, fade(c, alpha), theme.normal());
}
void toast(Toast &t, Rect r) {
    float age = float(now - t.start);
    if (age < 0 || age >= t.seconds || t.text.empty())
        return;
    float a = theme.reducedMotion || theme.duration <= 0
                  ? 1
                  : ease(std::min(age, t.seconds - age) / theme.duration);
    Overlay layer;
    banner(r, t.text, false, a);
}
void popover(WidgetId id, Rect anchor, std::string_view message, State s = {}) {
    auto &router = ctx.inputRouter;
    if (button(id, anchor, "Details", Variant::Standard, Icon::More, s))
        router.openPopup(id);
    if (router.popup != id || s.disabled)
        return;
    router.popupSeen = true;
    Overlay overlay;
    Rect r = floating(anchor, 320, 64);
    if (detail::overlayKey(GLFW_KEY_ESCAPE) || detail::activationKey(id) || detail::anyPressOutside(r))
        router.closePopup();
    else {
        card(r);
        text(inset(r, 8), message, theme.ink, theme.normal(), true);
    }
}
bool openModal(WidgetId id) {
    if (!id || ctx.customModal || ctx.modal.visible)
        return false;
    ctx.customModal = id;
    ctx.inputRouter.modalOpened();
    return true;
}
void closeModal() {
    if (ctx.customModal) {
        ctx.customModal = 0;
        ctx.inputRouter.modalClosed();
    }
}
void modal(WidgetId id, std::string_view title, float width, float height,
           const std::function<void(Rect)> &body) {
    if (!id || id != ctx.customModal)
        return;
    Overlay overlay(true);
    float w, h;
    detail::logicalWindowSize(w, h);
    fill({0, 0, w, h}, fade(theme.ink, .38f), 0);
    width = std::min(w, width);
    height = std::min(h, height);
    auto panel = Rect{(w - width) / 2, (h - height) / 2, width, height};
    sem::expose(id,panel,"dialog",title,sem::None);
    sem::Group dialog(id);
    card(panel);
    auto r = inset(panel, theme.padding);
    text({r.x, r.y, r.width, 34}, title, theme.ink, theme.heading());
    if (detail::overlayKey(GLFW_KEY_ESCAPE)) {
        closeModal();
        return;
    }
    Clip clip(r);
    body({r.x, r.y + 46, r.width, r.height - 46});
}
DialogResult messageBox(WidgetId id, std::string_view title, std::string_view message, bool confirm = false) {
    if (ctx.customModal != id)
        return DialogResult::Pending;
    DialogResult result = DialogResult::Pending;
    modal(id, title, 430, 200, [&](Rect r) {
        text({r.x, r.y, r.width, 44}, message, theme.ink, theme.normal());
        Rect row{r.x, r.y + r.height - 38, r.width, 38};
        auto ok = part(id, 0);
        if (!focusedWidget())
            focusWidget(ok);
        if (button(ok, slice(row, row.width - 104, 104), "OK", Variant::Primary))
            result = DialogResult::Accepted;
        if (confirm && button(part(id, 1), slice(row, row.width - 216, 104), "Cancel"))
            result = DialogResult::Cancelled;
        if (result != DialogResult::Pending)
            closeModal();
    });
    return !ctx.customModal && result == DialogResult::Pending ? DialogResult::Cancelled : result;
}
struct Palette {
    InputState query;
    int cursor = 0;
};
int commandPalette(WidgetId id, Palette &state, Names actions) {
    int chosen = -1;
    modal(id, "Run command", 500, 380, [&](Rect r) {
        if (!focusedWidget())
            focusWidget(state.query.identity.value);
        int move = detail::overlayKey(GLFW_KEY_DOWN) - detail::overlayKey(GLFW_KEY_UP);
        bool run = focusedWidget() == state.query.identity.value && detail::overlayKey(GLFW_KEY_ENTER);
        search({r.x, r.y, r.width, 36}, state.query);
        std::vector<int> matches;
        for (int i = 0; i < int(actions.size()); ++i)
            if (matchesText(actions[i], state.query.text))
                matches.push_back(i);
        if (matches.empty())
            return;
        state.cursor = std::clamp(state.cursor + move, 0, int(matches.size()) - 1);
        int first = std::max(0, state.cursor - 5);
        for (int j = first; j < std::min(first + 6, int(matches.size())); ++j) {
            int i = matches[j];
            if (button(part(id, i), {r.x, r.y + 44 + (j - first) * 41, r.width, 38}, actions[i],
                       Variant::Quiet, Icon::Play, {false, state.cursor == j}) ||
                (run && state.cursor == j))
                chosen = i;
        }
        if (chosen >= 0)
            closeModal();
    });
    return chosen;
}
