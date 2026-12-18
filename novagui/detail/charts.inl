enum class Plot { Line, Area, Bar, Horizontal, Pie, Donut, Sparkline, Scatter };
struct Chart {
    Plot type = Plot::Line;
    std::string_view title;
    Names labels;
    std::span<const Color> colors;
    std::function<std::string(float)> format;
    bool axes = true, legend = true;
};
struct ChartCursor {
    size_t index = 0;
};
// Cartesian series are sampled in input order. Slice charts require nonnegative values.
void chart(WidgetId id, Rect r, std::span<const Point> points, const Chart &cfg, ChartCursor &cursor,
           State s = {}) {
    if (points.empty() || r.width < 60 || r.height < 40)
        return;
    sem::expose(id,r,"chart",cfg.title,sem::Focus,s.disabled);
    auto h = interact(id, r, s.disabled);
    bool pie = cfg.type == Plot::Pie || cfg.type == Plot::Donut;
    bool horizontal = cfg.type == Plot::Horizontal;
    bool bars = cfg.type == Plot::Bar || horizontal;
    bool spark = cfg.type == Plot::Sparkline;
    bool axes = cfg.axes && !spark && !pie;
    auto fmt = [&](float v) {
        if (cfg.format)
            return cfg.format(v);
        char str[32];
        std::snprintf(str, sizeof str, "%.3g", v);
        return std::string(str);
    };
    auto color = [&](size_t j) {
        if (s.disabled)
            return theme.muted;
        if (!cfg.colors.empty())
            return cfg.colors[j % cfg.colors.size()];
        Color colors[] = {theme.accent, theme.success, theme.error, theme.muted,
                          mix(theme.accent, theme.success, .5f)};
        return colors[j % 5];
    };
    size_t n = points.size();
    auto name = [&](size_t i) {
        return i < cfg.labels.size() ? std::string(cfg.labels[i]) : fmt(points[i].x);
    };
    cursor.index = std::min(cursor.index, n - 1);
    if (h.focused) {
        int d = step(id);
        if (d)
            cursor.index = size_t(std::clamp<long long>(static_cast<long long>(cursor.index) + d, 0, n - 1));
        if (key(id, GLFW_KEY_HOME))
            cursor.index = 0;
        if (key(id, GLFW_KEY_END))
            cursor.index = n - 1;
    }
    Rect plot = inset(r, 5);
    bool showTip = h.focused;
    {
        Clip scope(r);
        if (!spark && (!cfg.title.empty() || cfg.legend)) {
            Rect title{plot.x, plot.y, plot.width, 26};
            if (cfg.legend)
                drawCircle(slice(title, 6, 0).x, title.y + 13, 4, color(0));
            text(slice(title, 16, title.width - 16), cfg.title, theme.ink,
                 {theme.body, FontWeight::Semibold});
            plot.y += 30;
            plot.height -= 30;
        }
        if (plot.height < 12)
            return;
        if (pie) {
            double total = 0;
            for (auto p : points)
                total += std::max(0.f, p.y);
            if (total <= 0)
                return;
            auto disc = slice(plot, 0, cfg.legend ? plot.width * .56f : plot.width);
            float radius = std::min(disc.width, disc.height) * .47f;
            float x = disc.x + disc.width / 2, y = disc.y + disc.height / 2;
            float hole = cfg.type == Plot::Donut ? radius * .58f : 0;
            constexpr double tau = 6.28318530718;
            double angle = std::atan2(ctx.mouseX - x, y - ctx.mouseY);
            if (angle < 0)
                angle += tau;
            double dist = std::hypot(ctx.mouseX - x, ctx.mouseY - y);
            double sum = 0;
            int emitted = 0;
            for (size_t i = 0; i < n; ++i) {
                double start = sum;
                sum += std::max(0.f, points[i].y);
                if (h.hover && dist >= hole && dist <= radius && angle >= tau * start / total &&
                    angle < tau * sum / total) {
                    cursor.index = i;
                    showTip = true;
                }
                int end = int(std::round(sum / total * 180));
                auto point = [&](int j, float rad) {
                    return Point{x + rad * float(std::sin(tau * j / 180)),
                                 y - rad * float(std::cos(tau * j / 180))};
                };
                for (; emitted < end; ++emitted) {
                    auto a = point(emitted, radius), b = point(emitted + 1, radius), c = point(emitted, hole);
                    detail::meshTriangle(a, b, c, color(i));
                    if (hole)
                        detail::meshTriangle(c, b, point(emitted + 1, hole), color(i));
                }
                if (cfg.legend && i * 25 + 24 <= plot.height) {
                    auto line = slice(plot, disc.width, plot.width - disc.width);
                    line.y += 25 * i;
                    line.height = 24;
                    drawCircle(slice(line, 6, 0).x, line.y + 12, 4, color(i));
                    caption(slice(line, 16, line.width - 16), name(i));
                }
            }
        } else {
            float xmin = points[0].x, xmax = xmin, ymin = bars || cfg.type == Plot::Area ? 0 : points[0].y,
                  ymax = ymin;
            for (auto p : points) {
                xmin = std::min(xmin, p.x);
                xmax = std::max(xmax, p.x);
                ymin = std::min(ymin, p.y);
                ymax = std::max(ymax, p.y);
            }
            float dx = xmax > xmin ? xmax - xmin : 1, dy = ymax > ymin ? ymax - ymin : 1;
            if (axes) {
                auto area = plot;
                plot = slice(area, 44, area.width - 48);
                plot.height -= 26;
                plot.y += 4;
                if (plot.height < 10 || plot.width < 10)
                    return;
                for (int j = 0; j < 3; ++j) {
                    float y = plot.y + j * plot.height / 2;
                    if (horizontal)
                        y = plot.y + (((n - 1) * j / 2) + .5f) * plot.height / n;
                    drawLine(plot.x, y, plot.x + plot.width, y, theme.line);
                    caption({slice(area, 0, 42).x, y - 10, 42, 20},
                            horizontal ? name((n - 1) * j / 2) : fmt(ymax - j * dy / 2));
                }
                for (int j : {0, 1}) {
                    auto label = slice(plot, j * (plot.width - 42), 42);
                    label.y += plot.height + 1;
                    label.height = 20;
                    caption(label, horizontal ? fmt(j ? ymax : ymin) : name(j ? n - 1 : 0));
                }
            }
            auto position = [&](size_t i) {
                auto p = points[i];
                float px = bars ? (i + .5f) / n : (p.x - xmin) / dx, py = (p.y - ymin) / dy;
                return Point{slice(plot, (horizontal ? py : px) * plot.width, 0).x,
                             plot.y + (horizontal ? px : 1 - py) * plot.height};
            };
            float base = horizontal ? slice(plot, -ymin / dy * plot.width, 0).x
                                    : plot.y + plot.height * (1 + ymin / dy);
            size_t budget =
                size_t(std::max(1.f, (horizontal ? plot.height : plot.width) * (bars ? .33f : 2.f)));
            size_t stride = 1 + (n - 1) / budget;
            float closest = 1e30f;
            Point last = position(0);
            for (size_t i = 0;; i = std::min(n - 1, i + stride)) {
                auto p = position(i);
                float distance = horizontal                  ? std::abs(p.y - ctx.mouseY)
                                 : cfg.type == Plot::Scatter ? std::hypot(p.x - ctx.mouseX, p.y - ctx.mouseY)
                                                             : std::abs(p.x - ctx.mouseX);
                if (h.hover && distance < closest) {
                    cursor.index = i;
                    showTip = true;
                    closest = distance;
                }
                if (bars) {
                    float thick = (horizontal ? plot.height : plot.width) * .68f * stride / n;
                    if (horizontal)
                        fill({std::min(base, p.x), p.y - thick / 2, std::abs(p.x - base), thick}, color(0),
                             2);
                    else
                        fill({p.x - thick / 2, std::min(p.y, base), thick, std::abs(p.y - base)}, color(0),
                             2);
                } else if (cfg.type == Plot::Scatter)
                    drawCircle(p.x, p.y, 3, color(0));
                else if (i) {
                    if (cfg.type == Plot::Area) {
                        auto tint = fade(color(0), .18f);
                        detail::meshTriangle(last, p, {last.x, base}, tint);
                        detail::meshTriangle({last.x, base}, p, {p.x, base}, tint);
                    }
                    drawLine(last.x, last.y, p.x, p.y, color(0), 2);
                }
                last = p;
                if (i == n - 1)
                    break;
            }
            if (showTip) {
                auto p = position(cursor.index);
                drawCircle(p.x, p.y, 4, theme.ink);
            }
        }
        ring(r, h, s);
    }
    if (showTip)
        tooltip(r, name(cursor.index) + "  /  " + fmt(points[cursor.index].y), id);
}
