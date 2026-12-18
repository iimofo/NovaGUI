#include "design.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shobjidl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif
namespace tinygui::ui {
Scheme systemScheme() {
#ifdef _WIN32
    HIGHCONTRASTW hc{sizeof(hc), 0, nullptr};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON))
        return Scheme::HighContrast;
    DWORD light = 1, size = sizeof(light);
    if (RegGetValueW(HKEY_CURRENT_USER, LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS &&
        !light)
        return Scheme::Dark;
#endif
    return Scheme::Light;
}
FileResult fileDialog(GLFWwindow *owner, FileAction action) {
#ifdef _WIN32
    FileResult result{FileStatus::Failed, {}};
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return result;
    IFileDialog *dialog = nullptr;
    if (SUCCEEDED(CoCreateInstance(action == FileAction::Save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog,
                                   nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
        DWORD flags = 0;
        if (SUCCEEDED(dialog->GetOptions(&flags)) &&
            SUCCEEDED(dialog->SetOptions(flags | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR |
                                         (action == FileAction::Directory ? FOS_PICKFOLDERS : 0)))) {
            HRESULT hr = dialog->Show(owner ? glfwGetWin32Window(owner) : nullptr);
            if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED))
                result.status = FileStatus::Cancelled;
            IShellItem *item = nullptr;
            if (SUCCEEDED(hr) && SUCCEEDED(dialog->GetResult(&item))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    result = {FileStatus::Chosen, path};
                    CoTaskMemFree(path);
                }
                item->Release();
            }
        }
        dialog->Release();
    }
    CoUninitialize();
    return result;
#else
    return {FileStatus::Unsupported, {}};
#endif
}
} // namespace tinygui::ui
