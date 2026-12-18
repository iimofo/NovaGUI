bool button(WidgetId id, Rect r, std::string_view label, Variant variant = Variant::Standard,
            Icon glyph = Icon::None, State s = {}) {
    sem::expose(id,r,"button",label.empty()?iconName(glyph):label,sem::Invoke|sem::Focus,s.disabled,s.selected);
    auto h = interact(id, r, s.disabled);
    if(sem::take(id,sem::Invoke))h.activated=true;
    bool primary = variant == Variant::Primary || s.selected;
    Color bg = primary ? theme.accent : variant == Variant::Danger ? theme.error : theme.control;
    Color fg = primary ? theme.onAccent : variant == Variant::Danger ? theme.canvas : theme.ink;
    if (variant == Variant::Quiet && !primary)
        bg = fade(theme.control, h.hot);
    bg = mix(bg, fg, h.held ? .18f : .08f * h.hot);
    if (s.disabled) {
        fg = theme.muted;
        bg = fade(theme.control, .48f);
    }
    fill(r, bg);
    if (variant == Variant::Standard && !primary)
        outline(r, theme.line);
    auto title = r;
    if (glyph != Icon::None) {
        icon(label.empty() ? r : slice(r, 4, 28), glyph, fg);
        title = slice(r, 30, r.width - 36);
    }
    text(title, label, fg, theme.normal(), true);
    if (showFocus(h.focused) && primary)
        outline(inset(r, 3), fg, 2);
    else
        ring(r, h, s);
    return h.activated;
}
bool iconButton(WidgetId id, Rect r, Icon glyph, State s = {}) {
    return button(id, r, "", Variant::Quiet, glyph, s);
}
bool mark(WidgetId id, Rect r, std::string_view label, bool &value, Mark type, State s = {}) {
    auto h = interact(id, r, s.disabled);
    sem::expose(id,r,type==Mark::Radio?"radio":type==Mark::Switch?"switch":"checkbox",label,sem::Focus|sem::Invoke,s.disabled,value,value?"true":"false");
    h.activated |= sem::take(id,sem::Invoke);
    if (h.activated)
        value = type == Mark::Radio || !value;
    bool toggle = type == Mark::Switch;
    float w = toggle ? 38 : 19;
    auto box = slice(r, 5, w);
    box.y += (r.height - 20) / 2;
    box.height = 20;
    Color fg = s.disabled ? theme.muted : theme.ink;
    Color c = s.disabled ? theme.muted : theme.accent;
    fill(box, value ? c : mix(theme.control, c, h.hot * .15f), type == Mark::Check ? 4 : 10);
    if (!value)
        drawRoundedBorder(box.x, box.y, w, 20, type == Mark::Check ? 4 : 10, theme.border, theme.muted);
    if (toggle) {
        auto pos = slice(box, value ? 21 : 3, 14);
        drawCircle(pos.x + 7, box.y + 10, 7, value ? theme.onAccent : fg);
    } else if (value && type == Mark::Radio)
        drawCircle(box.x + w / 2, box.y + 10, 4, theme.onAccent);
    else if (value)
        icon(box, Icon::Check, theme.onAccent, 15);
    text(slice(r, w + 14, r.width - w - 16), label, fg, theme.normal());
    ring(r, h, s);
    return h.activated;
}
bool toggle(WidgetId id, Rect r, std::string_view label, bool &v, State s = {}) {
    return mark(id, r, label, v, Mark::Switch, s);
}
bool checkbox(WidgetId id, Rect r, std::string_view label, bool &v, State s = {}) {
    return mark(id, r, label, v, Mark::Check, s);
}
bool radio(WidgetId id, Rect r, std::string_view label, bool selected, State s = {}) {
    return mark(id, r, label, selected, Mark::Radio, s);
}
bool radioGroup(WidgetId id, Rect r, Names names, int &index, State s = {}) {
    if (names.empty())
        return false;
    sem::expose(id,r,"group","Radio group",sem::None,s.disabled);
    sem::Group group(id);
    int old = index;
    for (int i = 0; i < int(names.size()); ++i) {
        auto child = part(id, i);
        if (radio(child, cell(r, i, names.size()), names[i], index == i, s))
            index = i;
        if (!s.disabled)
            if (int d = step(child)) {
                index = (i + d + int(names.size())) % int(names.size());
                focusWidget(part(id, index));
            }
    }
    return old != index;
}
bool slider(WidgetId id, Rect r, float &value, float low = 0, float high = 1, State s = {},
            float increment = 0) {
    sem::range(id,r,"Slider",value,low,high,s.disabled||high<=low||r.width<=22);
    auto old = value;
    detail::InputEvent e{};
    auto h = interact(id, r, s.disabled || high <= low || r.width <= 22, &e);
    float width = std::max(1.f, r.width - 22);
    if (!s.disabled && high > low && r.width > 22) {
        if (h.held || (h.activated && e.kind == detail::EventKind::Press)) {
            float f = ((h.held ? ctx.mouseX : e.x) - r.x - 11) / width;
            value = std::lerp(low, high, rtl() ? 1 - f : f);
        }
        if (h.focused) {
            value += step(id) * (increment > 0 ? increment : (high - low) / 100);
            if (key(id, GLFW_KEY_HOME))
                value = low;
            if (key(id, GLFW_KEY_END))
                value = high;
        }
        value = std::clamp(value, low, high);
    }
    float pos = high > low ? std::clamp((value - low) / (high - low), 0.f, 1.f) * width : 0;
    Rect track{r.x + 11, r.y + r.height / 2 - 2, width, 4};
    Color c = s.disabled ? theme.muted : theme.accent;
    fill(track, theme.line);
    fill(slice(track, 0, pos), c);
    float x = slice(track, pos, 0).x;
    drawCircle(x, track.y + 2, 9, c);
    drawCircle(x, track.y + 2, h.held ? 3 : 5, theme.surface);
    ring(r, h, s);
    return value != old;
}
bool rangeSlider(WidgetId id, Rect r, float &lo, float &hi, float min, float max, State s = {}) {
    // One focus target per thumb. Choose the nearest on pointer down.
    if (max <= min || r.width <= 22)
        return false;
    float width = r.width - 22;
    float a = width * std::clamp((lo - min) / (max - min), 0.f, 1.f),
          b = width * std::clamp((hi - min) / (max - min), 0.f, 1.f);
    float mid = 11 + (a + b) / 2;
    auto oldLo = lo, oldHi = hi;
    Rect track{r.x + 11, r.y + r.height / 2 - 2, width, 4};
    fill(track, theme.line);
    Color c = s.disabled ? theme.muted : theme.accent;
    fill(slice(track, a, b - a), c);
    for (int i = 0; i < 2; ++i) {
        auto child = part(id, i);
        auto zone = i ? slice(r, mid, r.width - mid) : slice(r, 0, mid);
        detail::InputEvent e{};
        auto h = interact(child, zone, s.disabled, &e);
        float &v = i ? hi : lo;
        sem::range(child,zone,i?"Maximum":"Minimum",v,i?lo:min,i?max:hi,s.disabled);
        if (!s.disabled) {
            if (h.held || (h.activated && e.kind == detail::EventKind::Press)) {
                float f = ((h.held ? ctx.mouseX : e.x) - r.x - 11) / width;
                v = std::lerp(min, max, rtl() ? 1 - f : f);
            }
            v = std::clamp(v + step(child) * (max - min) / 100, i ? std::clamp(lo, min, max) : min,
                           i ? max : std::clamp(hi, min, max));
        }
        float x = slice(track, i ? b : a, 0).x;
        drawCircle(x, track.y + 2, 9, c);
        drawCircle(x, track.y + 2, 4, theme.surface);
        ring(zone, h, s);
    }
    return oldLo != lo || oldHi != hi;
}
bool field(Rect r, InputState &edit, const char *hint, TextInputOptions options = {}, State s = {},
           Icon glyph = Icon::None) {
    auto id = edit.identity.value;
    auto area = r;
    fill(r, s.disabled ? theme.control : theme.surface);
    if (glyph != Icon::None) {
        icon(slice(r, 4, 28), glyph, theme.muted);
        area = slice(r, 28, r.width - 30);
    }
    bool active = false;
    if (s.disabled) {
        sem::expose(id,r,options.password?"password":"edit",hint?hint:"",sem::None,true,false,edit.text,options.password||options.sensitive);
        if (ctx.inputRouter.capture == id)
            ctx.inputRouter.capture = 0;
        if (focusedWidget() == id)
            focusWidget(0);
        text(area,
             edit.text.empty()  ? (hint ? hint : "")
             : options.password ? "********"
                                : edit.text,
             theme.muted, theme.normal());
    } else {
        options.font.size = theme.body;
        active = styledInput(area.x, area.y, area.width, area.height, edit, hint, options, &theme, rtl());
    }
    outline(r, s.error ? theme.error : active ? theme.accent : theme.line, active ? 2 : theme.border);
    return active;
}
bool search(Rect r, InputState &edit, State s = {}) {
    return field(r, edit, "Search", {}, s, Icon::Search);
}
bool password(Rect r, InputState &edit, State s = {}) {
    TextInputOptions o;
    o.password = true;
    return field(r, edit, "Password", o, s);
}
bool numeric(Rect r, Number &n, int &value, int low, int high, State s = {}) {
    if (high < low)
        return false;
    int old = value;
    auto reset = [&] {
        n.edit.text = std::to_string(value);
        n.edit.caret = n.edit.selAnchor = n.edit.text.size();
        n.edit.undoHistory.clear();
        n.edit.redoHistory.clear();
        n.last = value;
        n.ready = true;
    };
    if (!n.ready || n.last != value)
        reset();
    auto id = n.edit.identity.value;
    if (!s.disabled && focusedWidget() == id) {
        int d = int(key(id, GLFW_KEY_UP)) - int(key(id, GLFW_KEY_DOWN));
        if (d) {
            value = int(std::clamp<long long>(static_cast<long long>(value) + d, low, high));
            reset();
        }
    }
    TextInputOptions o;
    o.maxGraphemes = 11;
    o.validate = [](std::string_view v) {
        if (v.starts_with('-'))
            v.remove_prefix(1);
        return v.find_first_not_of("0123456789") == v.npos;
    };
    bool active = field(r, n.edit, "", o, s);
    if (!s.disabled) {
        auto &v = n.edit.text;
        int parsed = 0;
        auto end = v.data() + v.size();
        auto result = std::from_chars(v.data(), end, parsed);
        if (result.ec == std::errc{} && result.ptr == end && parsed >= low && parsed <= high)
            value = n.last = parsed;
        else if (active)
            outline(r, theme.error);
        else
            reset();
    }
    return value != old;
}
bool spinBox(WidgetId id, Rect r, Number &n, int &value, int low, int high, State s = {}) {
    int old = value;
    float w = std::min(r.width / 3, 32.f);
    if (button(part(id, 0), slice(r, 0, w), "", Variant::Standard, Icon::Remove,
               {s.disabled || value <= low}))
        --value;
    if (button(part(id, 1), slice(r, r.width - w, w), "", Variant::Standard, Icon::Add,
               {s.disabled || value >= high}))
        ++value;
    numeric(slice(r, w + 2, r.width - 2 * w - 4), n, value, low, high, s);
    return value != old;
}
struct Date {
    int year = 2026, month = 1, day = 1;
    Number fields[3];
};
struct Time {
    int hour = 12, minute = 0;
    Number fields[2];
};
bool datePicker(WidgetId id, Rect r, Date &d, State s = {}) {
    bool changed = spinBox(part(id, 0), cell(r, 0, 3, 4), d.fields[0], d.year, 1, 9999, s);
    changed |= spinBox(part(id, 1), cell(r, 1, 3, 4), d.fields[1], d.month, 1, 12, s);
    using namespace std::chrono;
    int end = unsigned((year{d.year} / month{unsigned(d.month)} / last).day());
    if (!s.disabled && d.day > end) {
        d.day = end;
        changed = true;
    }
    return spinBox(part(id, 2), cell(r, 2, 3, 4), d.fields[2], d.day, 1, end, s) || changed;
}
bool timePicker(WidgetId id, Rect r, Time &t, State s = {}) {
    bool changed = spinBox(part(id, 0), cell(r, 0, 2, 6), t.fields[0], t.hour, 0, 23, s);
    return spinBox(part(id, 1), cell(r, 1, 2, 6), t.fields[1], t.minute, 0, 59, s) || changed;
}
bool colorPicker(WidgetId id, Rect r, Color &c, State s = {}) {
    fill(slice(r, 0, 36), c);
    outline(slice(r, 0, 36), theme.line);
    auto tracks = slice(r, 44, r.width - 44);
    bool changed = false;
    int i = 0;
    for (float *p : {&c.r, &c.g, &c.b}) {
        auto box = cell(tracks, i, 3, 4);
        caption(slice(box, 0, 14), std::string_view("RGB").substr(i, 1));
        changed |= slider(part(id, i), slice(box, 14, box.width - 14), *p, 0, 1, s);
        ++i;
    }
    return changed;
}
