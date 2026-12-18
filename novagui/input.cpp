#include "input.h"
#include "detail/input_router.h"

#include <GLFW/glfw3.h>
#include <atomic>

namespace tinygui {
namespace {
using detail::InputLayer;
constexpr std::size_t historyLimit = 128;
GLFWwindow* clipboardWindow = nullptr;

std::size_t floorBoundary(std::string_view text, std::size_t cursor) {
    const auto cuts = graphemeBoundaries(text);
    const auto after = std::upper_bound(cuts.begin(), cuts.end(), cursor);
    return *std::prev(after);
}

bool permittedEdit(std::string_view candidate, const TextInputOptions& options) {
    return (options.maxGraphemes == std::numeric_limits<std::size_t>::max()
        || graphemeBoundaries(candidate).size() - 1 <= options.maxGraphemes)
        && (!options.validate || options.validate(candidate));
}

bool replay(InputState& state, const TextInputOptions& options, bool backwards) {
    auto& from = backwards ? state.undoHistory : state.redoHistory;
    auto& to = backwards ? state.redoHistory : state.undoHistory;
    if (options.readOnly || from.empty()) return false;
    const auto& edit = from.back();
    const auto& find = backwards ? edit.after : edit.before;
    const auto& insert = backwards ? edit.before : edit.after;
    if (edit.offset > state.text.size() || state.text.compare(edit.offset, find.size(), find) != 0) {
        state.undoHistory.clear();
        state.redoHistory.clear();
        return false;
    }
    auto candidate = state.text;
    candidate.replace(edit.offset, find.size(), insert);
    if (!permittedEdit(candidate, options)) return false;
    state.text = std::move(candidate);
    state.caret = backwards ? edit.beforeCaret : edit.afterCaret;
    state.selAnchor = backwards ? edit.beforeAnchor : edit.afterAnchor;
    state.visualAffinity = false;
    state.preferredX = -1;
    to.push_back(std::move(from.back()));
    from.pop_back();
    return true;
}

bool contains(Rect r, float x, float y) {
    return r.width > 0 && r.height > 0 && x >= r.x && y >= r.y
        && x < r.x + r.width && y < r.y + r.height;
}
}

WidgetId newWidgetId() {
    static std::atomic<WidgetId> id{1};
    return id.fetch_add(1, std::memory_order_relaxed);
}

bool replaceSelection(InputState& state, std::string_view value, const TextInputOptions& options) {
    if (options.readOnly) return false;
    const auto insertion = detail::sanitizeText(value, options.multiline);
    if (!value.empty() && insertion.empty()) return false;
    const auto caret = floorBoundary(state.text, state.caret);
    const auto anchor = floorBoundary(state.text, state.selAnchor);
    const auto a = std::min(caret, anchor), b = std::max(caret, anchor);
    auto candidate = state.text;
    candidate.replace(a, b - a, insertion);
    if (candidate == state.text || !permittedEdit(candidate, options)) return false;
    const auto boundaries = graphemeBoundaries(candidate);
    const auto after = *std::lower_bound(boundaries.begin(), boundaries.end(), a + insertion.size());
    if (state.undoHistory.size() >= historyLimit) state.undoHistory.erase(state.undoHistory.begin());
    state.undoHistory.push_back({a, state.text.substr(a, b - a), insertion, caret, anchor, after, after});
    state.redoHistory.clear();
    state.text = std::move(candidate);
    state.caret = state.selAnchor = after;
    state.visualAffinity = false;
    state.preferredX = -1;
    return true;
}

bool eraseGrapheme(InputState& state, bool backwards, const TextInputOptions& options) {
    if (options.readOnly) return false;
    const auto original = state.selAnchor;
    if (state.caret == state.selAnchor) {
        const auto cuts = graphemeBoundaries(state.text);
        auto edge = std::upper_bound(cuts.begin(), cuts.end(), state.caret);
        if (backwards && edge - cuts.begin() > 1) state.selAnchor = *(edge - 2);
        else if (!backwards && edge != cuts.end()) state.selAnchor = *edge;
    }
    if (replaceSelection(state, {}, options)) {
        state.undoHistory.back().beforeAnchor = original;
        return true;
    }
    state.selAnchor = original;
    return false;
}

bool undoEdit(InputState& state, const TextInputOptions& options) { return replay(state, options, true); }
bool redoEdit(InputState& state, const TextInputOptions& options) { return replay(state, options, false); }

std::string_view selectedText(const InputState& state) {
    const auto a = floorBoundary(state.text, std::min(state.caret, state.selAnchor));
    const auto b = floorBoundary(state.text, std::max(state.caret, state.selAnchor));
    return std::string_view(state.text).substr(a, b - a);
}

bool setClipboardText(std::string_view text) {
    if (!clipboardWindow || text.find('\0') != std::string_view::npos) return false;
    glfwGetError(nullptr);
    glfwSetClipboardString(clipboardWindow, std::string(text).c_str());
    return glfwGetError(nullptr) == GLFW_NO_ERROR;
}

std::string clipboardText() {
    if (!clipboardWindow) return {};
    const auto* text = glfwGetClipboardString(clipboardWindow);
    return text ? text : "";
}

namespace detail {
void bindClipboardWindow(GLFWwindow* window) { clipboardWindow = window; }

bool clipboardEdit(InputState& state, const TextInputOptions& options, ClipboardCommand command,
    const ClipboardAccess& access) {
    if (command == ClipboardCommand::Paste) {
        if (options.readOnly || !access.read) return false;
        const auto value = access.read();
        return !value.empty() && replaceSelection(state, value, options);
    }
    if (options.password || (command == ClipboardCommand::Cut && options.readOnly) || !access.write) return false;
    const auto selection = selectedText(state);
    if (selection.empty() || !access.write(selection)) return false;
    return command == ClipboardCommand::Cut && replaceSelection(state, {}, options);
}

bool InputRouter::permitted(InputLayer target, WidgetId id) const {
    if (target != priority) return false;
    return target != InputLayer::Popup || !id || id == popup;
}

void InputRouter::begin(bool modal, bool menu) {
    layer = InputLayer::Content;
    priority = modal ? InputLayer::Modal : menu ? InputLayer::Menu : popup ? InputLayer::Popup : InputLayer::Content;
    frame = std::move(pending);
    pending.clear();
    current.clear();
    submitted.clear();
    syntheticConsumed = false;
    popupSeen = false;
    for (auto& event : frame) {
        // Only deliberate input changes focus styling. Hover and modifier keys leave it intact.
        if (event.kind == EventKind::Press || event.kind == EventKind::Context)
            pointerFocus = true;
        else if (event.kind == EventKind::Key && event.value >= GLFW_KEY_SPACE &&
                 (event.value < GLFW_KEY_LEFT_SHIFT || event.value > GLFW_KEY_RIGHT_SUPER))
            pointerFocus = false;

        if (event.kind == EventKind::Release) {
            capture = 0;
            event.consumed = true;
        } else if (event.kind == EventKind::Press || event.kind == EventKind::Scroll) {
            if (capture && event.kind == EventKind::Press) {
                event.target = capture;
                continue;
            }
            const auto target = std::find_if(previous.rbegin(), previous.rend(), [&](const FocusEntry& entry) {
                return permitted(entry.layer, entry.id) && contains(entry.hit, event.x, event.y);
            });
            if (target != previous.rend()) {
                event.target = target->id;
                if (event.kind == EventKind::Press) focus = event.target;
            } else if (priority == InputLayer::Content && event.kind == EventKind::Press) {
                focus = 0;
            }
        } else if (event.kind == EventKind::Key && event.value == GLFW_KEY_TAB) {
            std::vector<WidgetId> order;
            for (const auto& entry : previous)
                if (permitted(entry.layer, entry.id)) order.push_back(entry.id);
            if (!order.empty()) {
                const auto located = std::find(order.begin(), order.end(), focus);
                const std::size_t size = order.size();
                const bool back = (event.modifiers & GLFW_MOD_SHIFT) != 0;
                if (located == order.end()) focus = back ? order.back() : order.front();
                else focus = order[(static_cast<std::size_t>(located - order.begin()) + (back ? size - 1 : 1)) % size];
            }
            event.consumed = true;
        } else {
            const auto owner = std::find_if(previous.begin(), previous.end(),
                [&](const FocusEntry& entry) { return entry.id == focus; });
            if ((owner != previous.end() && permitted(owner->layer, owner->id))
                || (priority == InputLayer::Popup && focus == popup)) event.target = focus;
        }
    }
}

void InputRouter::finish(bool held) {
    if (!held || !submitted.contains(capture)) capture = 0;
    if (focus && !submitted.contains(focus) && priority != InputLayer::Modal) focus = 0;
    if (popup && !popupSeen) closePopup();
    previous.swap(current);
    frame.clear();
}

void InputRouter::registerFocus(WidgetId id, Rect hit) {
    if (submitted.insert(id).second)
        current.push_back({id, hit, layer});
}

void InputRouter::openPopup(WidgetId id) {
    popup = id;
    popupSeen = true;
    priority = InputLayer::Popup;
    focus = id;
    capture = 0;
}

void InputRouter::closePopup() { popup = 0; }

void InputRouter::modalOpened() {
    if (priority != InputLayer::Modal) savedFocus = focus;
    priority = InputLayer::Modal;
    focus = 0;
    popup = capture = 0;
    for (auto& event : frame) event.consumed = true;
    syntheticConsumed = true;
}

void InputRouter::modalClosed() {
    focus = savedFocus;
    savedFocus = 0;
    for (auto& event : frame) event.consumed = true;
    syntheticConsumed = true;
}

bool InputRouter::takeKey(WidgetId id, int key) {
    for (auto& event : frame) {
        if (!event.consumed && event.kind == EventKind::Key && event.value == key && event.target == id) {
            event.consumed = true;
            return true;
        }
    }
    return false;
}
}
}
