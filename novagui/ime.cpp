#include "ime.h"
#define NOMINMAX
#include <windows.h>
#include <imm.h>
#include <commctrl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <string>
namespace tinygui::ime {
namespace {
struct Composition {
    HWND window{};
    std::uint64_t owner{};
    bool active{}, seen{}, secret{};
    int x{}, y{}, height{};
    std::string preedit;
    void clear() {
        active = false;
        preedit.clear();
    }
    void cancel() {
        if (active) {
            clear();
            if (auto im = ImmGetContext(window)) {
                ImmNotifyIME(im, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
                ImmReleaseContext(window, im);
            }
        }
        owner = 0;
    }
    void position() {
        if (auto im = ImmGetContext(window)) {
            CANDIDATEFORM candidate{0, CFS_EXCLUDE, {x, y + height}, {x, y, x + 2, y + height}};
            COMPOSITIONFORM form{CFS_POINT, {x, y}, {}};
            ImmSetCompositionWindow(im, &form);
            ImmSetCandidateWindow(im, &candidate);
            ImmReleaseContext(window, im);
        }
    }
} state;
LRESULT CALLBACK messages(HWND window, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    auto &s = state;
    if (msg == WM_KILLFOCUS)
        s.cancel();
    if (msg == WM_IME_SETCONTEXT && w)
        l &= ~LPARAM(ISC_SHOWUICOMPOSITIONWINDOW);
    if (s.owner && msg == WM_IME_STARTCOMPOSITION) {
        s.active = true;
        s.position();
        return 0;
    }
    if (msg == WM_IME_ENDCOMPOSITION)
        s.clear();
    if (s.owner && msg == WM_IME_COMPOSITION) {
        s.preedit.clear();
        if ((l & GCS_COMPSTR) && !s.secret) {
            if (auto im = ImmGetContext(window)) {
                wchar_t wide[1024];
                LONG bytes = ImmGetCompositionStringW(im, GCS_COMPSTR, wide, sizeof wide);
                ImmReleaseContext(window, im);
                if (bytes > 0 && bytes <= LONG(sizeof wide) && !(bytes % 2)) {
                    char utf8[4096];
                    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, bytes / 2, utf8,
                                                sizeof utf8, nullptr, nullptr);
                    if (n)
                        s.preedit.assign(utf8, n);
                }
            }
        }
        // Leave result delivery to DefWindowProc and GLFW's WM_CHAR callback.
        if (!(l & GCS_RESULTSTR))
            return 0;
    }
    return DefSubclassProc(window, msg, w, l);
}
} // namespace
bool attach(GLFWwindow *win) {
    detach();
    state.window = glfwGetWin32Window(win);
    if (SetWindowSubclass(state.window, messages, 61, 0))
        return true;
    state = {};
    return false;
}
void detach() {
    if (state.window) {
        state.cancel();
        RemoveWindowSubclass(state.window, messages, 61);
    }
    state = {};
}
bool composing() {
    return state.active;
}
void finish() {
    if (!state.seen && state.owner)
        state.cancel();
    state.seen = false;
}
std::string_view anchor(std::uint64_t id, int x, int y, int height, bool secret) {
    auto &s = state;
    if (!s.window)
        return {};
    if (s.owner != id || s.secret != secret)
        s.cancel();
    bool moved = s.owner != id || s.x != x || s.y != y || s.height != height;
    s.owner = id;
    s.seen = true;
    s.secret = secret;
    s.x = x;
    s.y = y;
    s.height = height;
    if (moved)
        s.position();
    return s.preedit;
}
} // namespace tinygui::ime
