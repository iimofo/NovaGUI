#include "accessibility.h"
#include "semantics.h"
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <oleauto.h>
#include <uiautomation.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <mutex>
#include <deque>
#include <atomic>
#include <cmath>
namespace tinygui::access {
namespace {
using namespace sem;
struct Channel {
    HWND hwnd;
    std::mutex mutex;
    std::shared_ptr<const Tree> current;
    std::deque<Request> pending;
    bool dispatched = false;
    std::shared_ptr<const Tree> read() {
        std::lock_guard lock(mutex);
        return current;
    }
};
std::shared_ptr<Channel> channel;
BSTR wide(const std::string &v) {
    int count = MultiByteToWideChar(CP_UTF8, 0, v.data(), int(v.size()), nullptr, 0);
    auto result = SysAllocStringLen(nullptr, count);
    if (result && count)
        MultiByteToWideChar(CP_UTF8, 0, v.data(), int(v.size()), result, count);
    return result;
}
int control(const std::string &role) {
    static const std::unordered_map<std::string, int> types = {
        {"navitem", UIA_ListItemControlTypeId}, {"button", UIA_ButtonControlTypeId},
        {"slider", UIA_SliderControlTypeId},    {"radio", UIA_RadioButtonControlTypeId},
        {"switch", UIA_CheckBoxControlTypeId},  {"checkbox", UIA_CheckBoxControlTypeId},
        {"edit", UIA_EditControlTypeId},        {"password", UIA_EditControlTypeId},
        {"window", UIA_WindowControlTypeId},    {"dialog", UIA_WindowControlTypeId},
        {"table", UIA_DataGridControlTypeId},   {"columnheader", UIA_HeaderItemControlTypeId},
        {"row", UIA_DataItemControlTypeId},     {"cell", UIA_TextControlTypeId},
        {"list", UIA_ListControlTypeId},        {"combobox", UIA_ComboBoxControlTypeId},
        {"tab", UIA_TabItemControlTypeId},      {"tablist", UIA_TabControlTypeId},
        {"tree", UIA_TreeControlTypeId},        {"treeitem", UIA_TreeItemControlTypeId},
        {"toolbar", UIA_ToolBarControlTypeId},  {"menuitem", UIA_MenuItemControlTypeId},
        {"pane", UIA_PaneControlTypeId},        {"chart", UIA_ImageControlTypeId}};
    auto it = types.find(role);
    return it == types.end() ? UIA_GroupControlTypeId : it->second;
}
using Simple = IRawElementProviderSimple;
using Fragment = IRawElementProviderFragment;
using Root = IRawElementProviderFragmentRoot;
class Provider final : public Simple,
                       public Fragment,
                       public Root,
                       public IInvokeProvider,
                       public IValueProvider,
                       public IRangeValueProvider,
                       public IToggleProvider,
                       public IExpandCollapseProvider,
                       public ISelectionProvider,
                       public ISelectionItemProvider,
                       public IScrollProvider,
                       public IGridProvider,
                       public IGridItemProvider,
                       public ITableProvider {
    std::atomic<ULONG> refs{1};
    std::shared_ptr<Channel> c;
    Id id;
    Node node() const {
        auto t = c->read();
        if (t)
            if (auto *n = t->find(id))
                return *n;
        return {};
    }
    Provider *make(Id key) { return key ? new Provider(c, key) : nullptr; }
    HRESULT post(Action act, double number = 0, std::string value = {}) {
        auto n = node();
        if (!n.id)
            return UIA_E_ELEMENTNOTAVAILABLE;
        if (!n.allowed(act))
            return UIA_E_ELEMENTNOTENABLED;
        std::lock_guard lock(c->mutex);
        if (c->pending.size() >= 32)
            return UIA_E_INVALIDOPERATION;
        c->pending.push_back({id, act, std::move(value), number});
        return S_OK;
    }
    HRESULT array(SAFEARRAY **out, bool headers) {
        auto t = c->read();
        if (!t)
            return UIA_E_ELEMENTNOTAVAILABLE;
        std::vector<Id> result;
        for (auto &n : t->nodes)
            if (n.parent == id && (headers ? n.role == "columnheader" : n.selected))
                result.push_back(n.id);
        *out = SafeArrayCreateVector(VT_UNKNOWN, 0, ULONG(result.size()));
        if (!*out)
            return E_OUTOFMEMORY;
        LONG i = 0;
        for (auto key : result) {
            Simple *p = make(key);
            SafeArrayPutElement(*out, &i, p);
            p->Release();
            ++i;
        }
        return S_OK;
    }

  public:
    Provider(std::shared_ptr<Channel> channel, Id key) : c(std::move(channel)), id(key) {}
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override {
        auto count = --refs;
        if (!count)
            delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (iid == IID_IUnknown || iid == __uuidof(Simple))
            *out = static_cast<Simple *>(this);
        else if (iid == __uuidof(Fragment))
            *out = static_cast<Fragment *>(this);
        else if (iid == __uuidof(Root) && id == root)
            *out = static_cast<Root *>(this);
        else {
            auto n = node();
            auto &r = n.role;
#define PATTERN(T, ok)                                                                                       \
    if (iid == __uuidof(T) && (ok))                                                                          \
        *out = static_cast<T *>(this);
            PATTERN(IInvokeProvider, n.actions & sem::Invoke)
            PATTERN(IValueProvider, r == "edit" && !n.sensitive)
            PATTERN(IRangeValueProvider, r == "slider" && !n.sensitive)
            PATTERN(IToggleProvider, r == "checkbox" || r == "switch")
            PATTERN(IExpandCollapseProvider, r == "accordion" || r == "combobox" || n.type == "branch")
            PATTERN(ISelectionProvider, r == "table" || r == "list" || r == "tablist" || r == "navigation")
            PATTERN(ISelectionItemProvider, r == "row" || r == "tab" || r == "navitem")
            PATTERN(IScrollProvider, n.actions & sem::Scroll)
            PATTERN(IGridProvider, r == "table")
            PATTERN(IGridItemProvider, r == "cell")
            PATTERN(ITableProvider, r == "table")
#undef PATTERN
        }
        if (!*out)
            return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions *out) override {
        *out = ProviderOptions_ServerSideProvider;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(Simple **out) override {
        *out = nullptr;
        return id == root ? UiaHostProviderFromHwnd(c->hwnd, out) : S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID pattern, IUnknown **out) override {
        *out = nullptr;
#define OFFER(X)                                                                                             \
    case UIA_##X##PatternId:                                                                                 \
        QueryInterface(__uuidof(I##X##Provider), reinterpret_cast<void **>(out));                            \
        break;
        switch (pattern) {
            OFFER(Invoke)
            OFFER(Value) OFFER(RangeValue) OFFER(Toggle) OFFER(ExpandCollapse) OFFER(Selection)
                OFFER(SelectionItem) OFFER(Scroll) OFFER(Grid) OFFER(GridItem) OFFER(Table)
        }
#undef OFFER
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID prop, VARIANT *out) override {
        VariantInit(out);
        auto n = node();
        if (!n.id)
            return UIA_E_ELEMENTNOTAVAILABLE;
        auto str = [&](const std::string &v) {
            out->vt = VT_BSTR;
            out->bstrVal = wide(v);
        };
        auto boolean = [&](bool v) {
            out->vt = VT_BOOL;
            out->boolVal = v ? VARIANT_TRUE : VARIANT_FALSE;
        };
        switch (prop) {
        case UIA_AutomationIdPropertyId:
            str(std::to_string(id));
            break;
        case UIA_NamePropertyId:
            str(n.role == "cell" ? n.name + " " + n.value : n.name);
            break;
        case UIA_HelpTextPropertyId:
            str(n.description);
            break;
        case UIA_ClassNamePropertyId:
            str(n.type);
            break;
        case UIA_FrameworkIdPropertyId:
            str("NovaGUI");
            break;
        case UIA_ControlTypePropertyId:
            out->vt = VT_I4;
            out->lVal = control(n.role);
            break;
        case UIA_IsKeyboardFocusablePropertyId:
            boolean(n.actions & sem::Focus);
            break;
        case UIA_HasKeyboardFocusPropertyId:
            boolean(n.focused);
            break;
        case UIA_IsEnabledPropertyId:
            boolean(n.enabled && !n.blocked);
            break;
        case UIA_IsPasswordPropertyId:
            boolean(n.sensitive);
            break;
        case UIA_IsOffscreenPropertyId:
            boolean(!n.visible);
            break;
        case UIA_IsControlElementPropertyId:
        case UIA_IsContentElementPropertyId:
            boolean(true);
            break;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection direction, Fragment **out) override {
        *out = nullptr;
        auto t = c->read();
        auto *n = t ? t->find(id) : nullptr;
        if (!n)
            return UIA_E_ELEMENTNOTAVAILABLE;
        Id key = 0;
        if (direction == NavigateDirection_Parent)
            key = n->parent;
        if (!n->children.empty()) {
            if (direction == NavigateDirection_FirstChild)
                key = n->children.front();
            if (direction == NavigateDirection_LastChild)
                key = n->children.back();
        }
        if (auto *parent = t->find(n->parent)) {
            auto &items = parent->children;
            auto i = std::find(items.begin(), items.end(), id);
            if (direction == NavigateDirection_NextSibling && i != items.end() && ++i != items.end())
                key = *i;
            if (direction == NavigateDirection_PreviousSibling && i != items.begin() && i != items.end())
                key = *--i;
        }
        *out = make(key);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY **out) override {
        *out = nullptr;
        if (id == root)
            return S_OK;
        *out = SafeArrayCreateVector(VT_I4, 0, 3);
        if (!*out)
            return E_OUTOFMEMORY;
        LONG parts[] = {UiaAppendRuntimeId, LONG(id >> 32), LONG(id)};
        for (LONG j = 0; j < 3; ++j)
            SafeArrayPutElement(*out, &j, &parts[j]);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect *out) override {
        auto n = node();
        auto r = n.screen;
        *out = {r.x, r.y, r.width, r.height};
        return n.id ? S_OK : UIA_E_ELEMENTNOTAVAILABLE;
    }
    HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY **out) override {
        *out = nullptr;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetFocus() override { return post(sem::Focus); }
    HRESULT STDMETHODCALLTYPE get_FragmentRoot(Root **out) override {
        *out = make(root);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x, double y, Fragment **out) override {
        *out = nullptr;
        auto t = c->read();
        if (!t)
            return UIA_E_ELEMENTNOTAVAILABLE;
        x = (x - t->origin.x) / t->scale.x;
        y = (y - t->origin.y) / t->scale.y;
        for (auto i = t->nodes.rbegin(); i != t->nodes.rend(); ++i) {
            auto r = i->clip;
            if (!i->blocked && x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height) {
                *out = make(i->id);
                break;
            }
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetFocus(Fragment **out) override {
        *out = nullptr;
        auto t = c->read();
        if (t)
            for (auto &n : t->nodes)
                if (n.focused) {
                    *out = make(n.id);
                    break;
                }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Invoke() override { return post(sem::Invoke); }
    HRESULT STDMETHODCALLTYPE Toggle() override { return Invoke(); }
    HRESULT STDMETHODCALLTYPE get_ToggleState(ToggleState *out) override {
        *out = node().selected ? ToggleState_On : ToggleState_Off;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL *out) override {
        *out = !(node().actions & sem::Set);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR value) override {
        if (!value || wcsnlen(value, 4097) > 4096)
            return E_INVALIDARG;
        int bytes =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, -1, nullptr, 0, nullptr, nullptr);
        if (!bytes)
            return E_INVALIDARG;
        std::string text(bytes, 0);
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, -1, text.data(), bytes, nullptr, nullptr);
        text.pop_back();
        return post(sem::Set, 0, std::move(text));
    }
    HRESULT STDMETHODCALLTYPE get_Value(BSTR *out) override {
        auto n = node();
        if (n.sensitive)
            return E_ACCESSDENIED;
        *out = wide(n.value);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetValue(double value) override {
        auto n = node();
        return value >= n.min && value <= n.max ? post(sem::Set, value) : E_INVALIDARG;
    }
    HRESULT STDMETHODCALLTYPE get_Value(double *out) override {
        *out = node().number;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Maximum(double *out) override {
        *out = node().max;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Minimum(double *out) override {
        *out = node().min;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_LargeChange(double *out) override {
        auto n = node();
        *out = (n.max - n.min) / 10;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_SmallChange(double *out) override {
        auto n = node();
        *out = (n.max - n.min) / 100;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Expand() override { return node().expanded ? S_OK : Invoke(); }
    HRESULT STDMETHODCALLTYPE Collapse() override { return node().expanded ? Invoke() : S_OK; }
    HRESULT STDMETHODCALLTYPE get_ExpandCollapseState(ExpandCollapseState *out) override {
        *out = node().expanded ? ExpandCollapseState_Expanded : ExpandCollapseState_Collapsed;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY **out) override { return array(out, false); }
    HRESULT STDMETHODCALLTYPE get_CanSelectMultiple(BOOL *out) override {
        *out = node().multiple;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_IsSelectionRequired(BOOL *out) override {
        *out = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Select() override { return Invoke(); }
    HRESULT STDMETHODCALLTYPE AddToSelection() override {
        return node().selected ? S_OK : post(sem::Select, 1);
    }
    HRESULT STDMETHODCALLTYPE RemoveFromSelection() override {
        return node().selected ? post(sem::Select, -1) : S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_IsSelected(BOOL *out) override {
        *out = node().selected;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_SelectionContainer(Simple **out) override {
        *out = make(node().parent);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Scroll(ScrollAmount x, ScrollAmount y) override {
        if (x != ScrollAmount_NoAmount)
            return E_INVALIDARG;
        int delta = int(y) - 2;
        if (!delta)
            return S_OK;
        return post(sem::Scroll, std::abs(delta) == 2 ? delta * node().bounds.height * .45 : delta * 32);
    }
    HRESULT STDMETHODCALLTYPE SetScrollPercent(double x, double y) override {
        if (x != -1 || !(y >= 0 && y <= 100))
            return E_INVALIDARG;
        auto n = node();
        return post(sem::Scroll, n.max * y / 100 - n.number);
    }
    HRESULT STDMETHODCALLTYPE get_HorizontalScrollPercent(double *out) override {
        *out = -1;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_VerticalScrollPercent(double *out) override {
        auto n = node();
        *out = n.max > 0 ? 100 * n.number / n.max : -1;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_HorizontalViewSize(double *out) override {
        *out = 100;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_VerticalViewSize(double *out) override {
        auto n = node();
        *out = 100 * n.bounds.height / std::max(1.f, n.bounds.height + n.max);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_HorizontallyScrollable(BOOL *out) override {
        *out = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_VerticallyScrollable(BOOL *out) override {
        *out = node().max > 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetItem(int row, int col, Simple **out) override {
        *out = nullptr;
        auto t = c->read();
        if (t)
            for (auto &n : t->nodes)
                if (n.role == "cell" && n.row == size_t(row) && n.column == size_t(col)) {
                    auto parent = t->find(n.parent);
                    if (parent && parent->parent == id) {
                        *out = make(n.id);
                        return S_OK;
                    }
                }
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    HRESULT STDMETHODCALLTYPE get_RowCount(int *out) override {
        *out = int(node().rows);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_ColumnCount(int *out) override {
        *out = int(node().columns);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Row(int *out) override {
        *out = int(node().row);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Column(int *out) override {
        *out = int(node().column);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_RowSpan(int *out) override {
        *out = 1;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_ColumnSpan(int *out) override {
        *out = 1;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_ContainingGrid(Simple **out) override {
        auto t = c->read();
        auto parent = t ? t->find(node().parent) : nullptr;
        *out = parent ? make(parent->parent) : nullptr;
        return *out ? S_OK : UIA_E_ELEMENTNOTAVAILABLE;
    }
    HRESULT STDMETHODCALLTYPE GetRowHeaders(SAFEARRAY **out) override {
        *out = SafeArrayCreateVector(VT_UNKNOWN, 0, 0);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetColumnHeaders(SAFEARRAY **out) override { return array(out, true); }
    HRESULT STDMETHODCALLTYPE get_RowOrColumnMajor(RowOrColumnMajor *out) override {
        *out = RowOrColumnMajor_RowMajor;
        return S_OK;
    }
};
LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_GETOBJECT && LONG(lp) == UiaRootObjectId && channel) {
        auto p = new Provider(channel, root);
        auto result = UiaReturnRawElementProvider(w, wp, lp, p);
        p->Release();
        return result;
    }
    return DefSubclassProc(w, msg, wp, lp);
}
} // namespace
bool enable(GLFWwindow *window) {
    if (channel || !window)
        return false;
    auto hwnd = glfwGetWin32Window(window);
    if (!SetWindowSubclass(hwnd, proc, 601, 0))
        return false;
    channel = std::make_shared<Channel>();
    channel->hwnd = hwnd;
    session.enabled = true;
    return true;
}
void begin() {
    if (!channel || session.request.action != None)
        return;
    std::lock_guard lock(channel->mutex);
    if (!channel->pending.empty()) {
        session.request = std::move(channel->pending.front());
        channel->pending.pop_front();
        channel->dispatched = true;
    }
}
void publish() {
    if (!channel || !session.snapshot)
        return;
    if (channel->dispatched) {
        session.request = {};
        channel->dispatched = false;
    }
    auto old = channel->read();
    {
        std::lock_guard lock(channel->mutex);
        channel->current = session.snapshot;
    }
    if (!old || !UiaClientsAreListening())
        return;
    for (auto &n : session.snapshot->nodes) {
        auto *prev = old->find(n.id);
        bool focus = n.focused && (!prev || !prev->focused);
        if (!focus && (!prev || (prev->selected == n.selected && prev->value == n.value &&
                                 prev->expanded == n.expanded && prev->enabled == n.enabled)))
            continue;
        auto *p = new Provider(channel, n.id);
        if (focus)
            UiaRaiseAutomationEvent(p, UIA_AutomationFocusChangedEventId);
        if (prev) {
            auto changed = [&](int prop, int before, int after) {
                VARIANT a{}, b{};
                a.vt = b.vt = VT_I4;
                a.lVal = before;
                b.lVal = after;
                UiaRaiseAutomationPropertyChangedEvent(p, prop, a, b);
            };
            if (prev->enabled != n.enabled) {
                VARIANT a{}, b{};
                a.vt = b.vt = VT_BOOL;
                a.boolVal = prev->enabled ? VARIANT_TRUE : VARIANT_FALSE;
                b.boolVal = n.enabled ? VARIANT_TRUE : VARIANT_FALSE;
                UiaRaiseAutomationPropertyChangedEvent(p, UIA_IsEnabledPropertyId, a, b);
            }
            if (n.role == "slider" && !n.sensitive && !prev->sensitive && prev->number != n.number) {
                VARIANT a{}, b{};
                a.vt = b.vt = VT_R8;
                a.dblVal = prev->number;
                b.dblVal = n.number;
                UiaRaiseAutomationPropertyChangedEvent(p, UIA_RangeValueValuePropertyId, a, b);
            }
            if (prev->selected != n.selected) {
                if (n.role == "checkbox" || n.role == "switch")
                    changed(UIA_ToggleToggleStatePropertyId, prev->selected, n.selected);
                else
                    UiaRaiseAutomationEvent(p, n.selected
                                                   ? UIA_SelectionItem_ElementSelectedEventId
                                                   : UIA_SelectionItem_ElementRemovedFromSelectionEventId);
            }
            if (prev->expanded != n.expanded)
                changed(UIA_ExpandCollapseExpandCollapseStatePropertyId, prev->expanded, n.expanded);
            if (prev->value != n.value && !n.sensitive && n.role == "edit")
                UiaRaiseAutomationEvent(p, UIA_Text_TextChangedEventId);
        }
        p->Release();
    }
}
void disable() {
    if (!channel)
        return;
    RemoveWindowSubclass(channel->hwnd, proc, 601);
    UiaReturnRawElementProvider(channel->hwnd, 0, 0, nullptr);
    {
        std::lock_guard lock(channel->mutex);
        channel->current.reset();
    }
    channel.reset();
}
} // namespace tinygui::access
