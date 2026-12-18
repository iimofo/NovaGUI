#include "bridge.h"
#include "ipc.h"
#include "protocol.h"
#include "tinygui.h"
#include <wincodec.h>
namespace tinygui::mcp {
namespace {
using namespace novaipc;
J rect(Rect r) {
    return J::array({r.x, r.y, r.width, r.height});
}
J describe(const sem::Node &n) {
    J children = J::array(), actions = J::array();
    for (auto child : n.children)
        children.push_back(std::to_string(child));
    if (n.actions & sem::Focus)
        actions.push_back("focus");
    if (n.actions & sem::Invoke)
        actions.push_back("invoke");
    if (n.actions & sem::Set)
        actions.push_back("set");
    if (n.actions & sem::Type)
        actions.push_back("type");
    if (n.actions & sem::Scroll)
        actions.push_back("scroll");
    if (n.actions & sem::Select)
        actions.push_back("select");
    J out = {{"id", std::to_string(n.id)},
             {"parent", std::to_string(n.parent)},
             {"children", children},
             {"name", n.name},
             {"description", n.description},
             {"role", n.role},
             {"type", n.type},
             {"actions", actions},
             {"enabled", n.enabled},
             {"visible", n.visible},
             {"blocked", n.blocked},
             {"focused", n.focused},
             {"selected", n.selected},
             {"expanded", n.expanded},
             {"bounds", rect(n.bounds)},
             {"screen", rect(n.screen)},
             {"clip", rect(n.clip)},
             {"clipped", n.clipped},
             {"padding", n.padding},
             {"margin", n.margin}};
    if (!n.sensitive)
        out["value"] = n.value;
    if (n.rows || n.columns) {
        out["rows"] = n.rows;
        out["columns"] = n.columns;
    }
    if (n.role == "row" || n.role == "cell") {
        out["row"] = n.row;
        out["column"] = n.column;
    }
    if (n.role == "slider" && !n.sensitive) {
        out["minimum"] = n.min;
        out["maximum"] = n.max;
    }
    return out;
}
std::string base64(const std::vector<unsigned char> &bytes) {
    static const char *digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    unsigned value = 0, bits = 0;
    for (auto c : bytes) {
        value = (value << 8) | c;
        bits += 8;
        while (bits >= 6) {
            bits -= 6;
            out += digits[(value >> bits) & 63];
        }
    }
    if (bits)
        out += digits[(value << (6 - bits)) & 63];
    while (out.size() % 4)
        out += '=';
    return out;
}
template <class T> struct Ptr {
    T *p = nullptr;
    ~Ptr() {
        if (p)
            p->Release();
    }
    T *operator->() { return p; }
};
void check(HRESULT hr) {
    if (FAILED(hr))
        throw std::runtime_error("PNG encoding");
}
J capture() {
    int w, h;
    glfwGetFramebufferSize(ctx.window, &w, &h);
    if (w <= 0 || h <= 0 || int64_t(w) * h > 12000000)
        return {{"error", "Invalid framebuffer extent"}};
    std::vector<BYTE> pixels(size_t(w) * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    if (glGetError() != GL_NO_ERROR)
        return {{"error", "Framebuffer unavailable"}};
    for (int y = 0; y < h / 2; ++y)
        std::swap_ranges(pixels.data() + y * w * 4, pixels.data() + (y + 1) * w * 4,
                         pixels.data() + (h - y - 1) * w * 4);
    for (size_t j = 0; j < pixels.size(); j += 4) {
        std::swap(pixels[j], pixels[j + 2]);
        pixels[j + 3] = 255;
    }
    struct Com {
        Com() { check(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)); }
        ~Com() { CoUninitialize(); }
    } apartment;
    Ptr<IWICImagingFactory> factory;
    Ptr<IStream> stream;
    Ptr<IWICBitmapEncoder> encoder;
    Ptr<IWICBitmapFrameEncode> frame;
    check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory.p)));
    check(CreateStreamOnHGlobal(nullptr, TRUE, &stream.p));
    check(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder.p));
    check(encoder->Initialize(stream.p, WICBitmapEncoderNoCache));
    check(encoder->CreateNewFrame(&frame.p, nullptr));
    check(frame->Initialize(nullptr));
    check(frame->SetSize(w, h));
    auto format = GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&format));
    if (format != GUID_WICPixelFormat32bppBGRA)
        throw std::runtime_error("format");
    check(frame->WritePixels(h, w * 4, DWORD(pixels.size()), pixels.data()));
    check(frame->Commit());
    check(encoder->Commit());
    STATSTG stats{};
    check(stream->Stat(&stats, STATFLAG_NONAME));
    if (stats.cbSize.QuadPart > 3000000)
        return {{"error", "Frame too large"}};
    std::vector<BYTE> data(stats.cbSize.LowPart);
    check(stream->Seek({}, STREAM_SEEK_SET, nullptr));
    ULONG read = 0;
    check(stream->Read(data.data(), ULONG(data.size()), &read));
    if (read != data.size())
        throw std::runtime_error("stream");
    return {{"width", w}, {"height", h}, {"png", base64(data)}};
}
} // namespace
struct Bridge::Impl {
    Endpoint pipe;
    Mode mode;
    std::function<bool(sem::Id)> permitted;
    bool awaiting = false;
    explicit Impl(Mode m, std::function<bool(sem::Id)> fn) : mode(m), permitted(std::move(fn)) {}
    void reply(J data) {
        pipe.reply(data.dump(-1, ' ', false, J::error_handler_t::replace));
        pipe.poll();
    }
    void handle(const J &req, ui::Theme &theme) {
        auto name = req.at("tool").get<std::string>();
        auto &a = req.at("args");
        if (req.at("version") != 1 || req.size() != 3 || !validate(name, a) || a.at("app") != pipe.id)
            throw std::invalid_argument("Invalid request");
        if (mode == Mode::ReadOnly && mutates(name)) {
            reply({{"error", "Read-only bridge"}});
            return;
        }
        auto &session = sem::session;
        auto tree = session.snapshot;
        if (!tree) {
            reply({{"error", "No frame"}});
            return;
        }
        if (name == "inspect_theme") {
            reply(parse(ui::exportTheme(theme)));
            return;
        }
        if (name == "set_theme_token") {
            if (ctx.inputRouter.popup || ctx.customModal || ctx.modal.visible || ctx.activeMenu >= 0)
                throw std::invalid_argument("blocked");
            J patch = J::object();
            patch[a.at("token").get<std::string>()] = a.at("amount");
            if (!ui::importTheme(patch.dump(), theme))
                throw std::invalid_argument("token");
            reply({{"changed", true}});
            return;
        }
        if (name == "get_render_stats") {
            auto stats = rendererStats();
            reply({{"drawCalls", stats.drawCalls},
                   {"vertices", stats.vertices},
                   {"triangles", stats.triangles},
                   {"cpuMs", stats.recordingMs + stats.submissionMs},
                   {"gpuMs", stats.gpuMs},
                   {"semanticNodes", tree->nodes.size()}});
            return;
        }
        if (name == "capture_frame") {
            ctx.afterSubmit = [this] {
                try {
                    auto snapshot = sem::session.snapshot;
                    if (!snapshot || snapshot->duplicates ||
                        std::any_of(snapshot->nodes.begin(), snapshot->nodes.end(),
                                    [](auto &node) { return node.sensitive; }))
                        reply({{"error", "Sensitive or ambiguous frame"}});
                    else
                        reply(capture());
                } catch (...) {
                    reply({{"error", "Frame unavailable"}});
                }
            };
            return;
        }
        if (name == "get_widget_tree" || name == "find_widget") {
            J items = J::array();
            auto query = a.value("query", "");
            for (auto &n : tree->nodes)
                if (query.empty() ||
                    (n.visible && (ui::matchesText(n.name, query) || ui::matchesText(n.role, query)))) {
                    if (items.size() == 1024)
                        break;
                    items.push_back(describe(n));
                }
            reply({{"nodes", items},
                   {"total", tree->nodes.size()},
                   {"app", pipe.id},
                   {"interactive", mode == Mode::Interactive}});
            return;
        }
        if (name == "inspect_accessibility") {
            J missing = J::array(), clipped = J::array();
            for (auto &n : tree->nodes) {
                if (n.name.empty())
                    missing.push_back(std::to_string(n.id));
                if (n.clipped)
                    clipped.push_back(std::to_string(n.id));
            }
            reply({{"duplicates", tree->duplicates}, {"unnamed", missing}, {"clipped", clipped}});
            return;
        }
        auto id = std::stoull(a.at("id").get<std::string>());
        auto *n = tree->find(id);
        if (!n) {
            reply({{"error", "Unknown widget"}});
            return;
        }
        if (name == "inspect_layout" || name == "inspect_widget") {
            reply(describe(*n));
            return;
        }
        if (name == "run_ui_test") {
            auto expect = a.at("expect").get<std::string>();
            std::map<std::string, bool> states = {{"enabled", n->enabled},   {"disabled", !n->enabled},
                                                  {"selected", n->selected}, {"focused", n->focused},
                                                  {"visible", n->visible},   {"blocked", n->blocked}};
            reply({{"passed", states.at(expect)}, {"expected", expect}});
            return;
        }
        sem::Request q;
        q.id = id;
        if (name == "click_widget")
            q.action = sem::Invoke;
        if (name == "focus_widget")
            q.action = sem::Focus;
        if (name == "scroll_container") {
            q.action = sem::Scroll;
            q.number = a.at("delta");
        }
        if (name == "type_text") {
            q.action = sem::Type;
            q.text = a.at("text");
        }
        if (name == "set_widget_value") {
            q.action = sem::Set;
            if (n->role == "slider")
                q.number = a.at("value").get<double>();
            else
                q.text = a.at("value").get<std::string>();
        }
        if (tree->duplicates || !n->allowed(q.action) || n->sensitive || (permitted && !permitted(id)) ||
            session.request.action != sem::None) {
            reply({{"error", "Widget disabled, hidden, blocked, sensitive or unsupported"}});
            return;
        }
        session.request = std::move(q);
        awaiting = true;
    }
};
Bridge::Bridge(Mode mode, std::function<bool(sem::Id)> permit)
    : p(std::make_unique<Impl>(mode, std::move(permit))) {
    sem::session.enabled = true;
}
Bridge::~Bridge() {
    ctx.afterSubmit = {};
}
void Bridge::pump(ui::Theme &theme) {
    ctx.afterSubmit = {};
    if (p->awaiting) {
        auto &q = sem::session.request;
        if (q.consumed)
            p->reply({{"applied", true}, {"id", std::to_string(q.id)}});
        else
            p->reply({{"error", "Action rejected by current frame"}});
        q = {};
        p->awaiting = false;
    }
    auto message = p->pipe.poll();
    if (message.empty())
        return;
    try {
        p->handle(parse(message), theme);
    } catch (...) {
        p->reply({{"error", "Invalid bridge request"}});
    }
}
} // namespace tinygui::mcp
