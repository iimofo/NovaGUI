#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include "novagui/design.h"
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
using namespace tinygui::ui;
namespace {
fs::path target;
HWND parent;
bool directory, sent, overwrite, confirmed;
int ticks;
BOOL CALLBACK input(HWND h, LPARAM) {
    wchar_t cls[64]{};
    GetClassNameW(h, cls, 64);
    if (IsWindowVisible(h) && wcscmp(cls, L"Edit") == 0) {
        parent = GetAncestor(h, GA_ROOT);
        sent = true;
        SetWindowTextW(h, target.c_str());
        PostMessageW(GetAncestor(h, GA_ROOT), WM_COMMAND, IDOK, 0);
        return FALSE;
    }
    return TRUE;
}
BOOL CALLBACK window(HWND h, LPARAM) {
    wchar_t cls[64]{};
    GetClassNameW(h, cls, 64);
    if (!IsWindowVisible(h) || wcscmp(cls, L"#32770"))
        return TRUE;
    if (ticks > 14)
        PostMessageW(h, WM_CLOSE, 0, 0);
    else if (!sent)
        EnumChildWindows(h, input, 0);
    else if (directory && h == parent && ticks == 5)
        PostMessageW(h, WM_COMMAND, IDOK, 0);
    else if (overwrite && GetWindow(h, GW_OWNER) == parent && IsWindowEnabled(h) &&
             !IsWindowEnabled(GetWindow(h, GW_OWNER))) {
        confirmed = true;
        PostMessageW(h, TDM_CLICK_BUTTON, IDYES, 0);
    }
    return TRUE;
}
void CALLBACK tick(HWND, UINT, UINT_PTR, DWORD) {
    ++ticks;
    EnumThreadWindows(GetCurrentThreadId(), window, 0);
}
bool check(FileAction a, const fs::path &file, bool replace = false) {
    directory = a == FileAction::Directory;
    target = file;
    sent = confirmed = false;
    overwrite = replace;
    ticks = 0;
    auto timer = SetTimer(nullptr, 0, 250, tick);
    if (!timer)
        return false;
    auto result = fileDialog(nullptr, a);
    KillTimer(nullptr, timer);
    bool pass = sent && result.status == FileStatus::Chosen && result.path == file && confirmed == replace;
    std::cout << "dialog " << int(a) << " submitted " << sent << " confirmed " << confirmed << " match "
              << pass << std::endl;
    return pass;
}
} // namespace
int main() {
    auto dir = fs::temp_directory_path() / ("NovaGUI dialog " + std::to_string(GetCurrentProcessId()));
    if (!fs::create_directory(dir))
        return 2;
    auto existing = dir / "existing.txt", fresh = dir / "new file.txt";
    std::ofstream(existing) << "sentinel";
    bool pass = check(FileAction::Open, existing) && check(FileAction::Save, fresh) &&
                check(FileAction::Save, existing, true) && check(FileAction::Directory, dir);
    std::string content;
    std::ifstream(existing) >> content;
    fs::remove(existing);
    return fs::remove(dir) && pass && content == "sentinel" ? 0 : 1;
}
