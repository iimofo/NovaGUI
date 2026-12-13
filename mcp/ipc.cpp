#include "ipc.h"
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <memory>
#include <sddl.h>
#include <stdexcept>
namespace novaipc {
namespace {
struct Handle {
    HANDLE h;
    ~Handle() {
        if (h != INVALID_HANDLE_VALUE && h)
            CloseHandle(h);
    }
};
std::string sid() {
    Handle token{nullptr};
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.h))
        throw std::runtime_error("No token");
    DWORD bytes = 0;
    GetTokenInformation(token.h, TokenUser, nullptr, 0, &bytes);
    std::vector<unsigned char> buffer(bytes);
    if (!GetTokenInformation(token.h, TokenUser, buffer.data(), bytes, &bytes))
        throw std::runtime_error("No user");
    LPSTR raw = nullptr;
    if (!ConvertSidToStringSidA(reinterpret_cast<TOKEN_USER *>(buffer.data())->User.Sid, &raw))
        throw std::runtime_error("No SID");
    std::string result = raw;
    LocalFree(raw);
    return result;
}
const std::string &prefix() {
    static auto value = "NovaGUI-v1-" + sid() + "-";
    return value;
}
constexpr auto base = R"(\\.\pipe\)";
bool valid(const std::string &id) {
    auto p = id.find('-');
    return p >= 1 && p <= 10 && id.size() == p + 33 && id.find_first_not_of("0123456789") == p &&
           id.find_first_not_of("0123456789abcdef", p + 1) == id.npos;
}
} // namespace
std::vector<std::string> applications() {
    std::vector<std::string> result;
    WIN32_FIND_DATAA data{};
    auto search = FindFirstFileA((base + prefix() + "*").c_str(), &data);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            std::string name = data.cFileName;
            if (name.starts_with(prefix())) {
                auto id = name.substr(prefix().size());
                if (valid(id))
                    result.push_back(id);
            }
        } while (result.size() < 64 && FindNextFileA(search, &data));
        FindClose(search);
    }
    return result;
}
Endpoint::Endpoint() {
    GUID guid{};
    if (FAILED(CoCreateGuid(&guid)))
        throw std::runtime_error("No GUID");
    id = std::to_string(GetCurrentProcessId()) + "-";
    for (auto b : std::string_view(reinterpret_cast<char *>(&guid), 16)) {
        constexpr auto digits = "0123456789abcdef";
        id += digits[(b >> 4) & 15];
        id += digits[b & 15];
    }
    PSECURITY_DESCRIPTOR sd = nullptr;
    auto dacl = "D:P(A;;GA;;;" + sid() + ")";
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(dacl.c_str(), SDDL_REVISION_1, &sd, nullptr))
        throw std::runtime_error("DACL");
    SECURITY_ATTRIBUTES sa{sizeof(sa), sd, FALSE};
    handle =
        CreateNamedPipeA((base + prefix() + id).c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
                         PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_NOWAIT | PIPE_REJECT_REMOTE_CLIENTS, 1,
                         262144, inputLimit, 0, &sa);
    LocalFree(sd);
    if (handle == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Cannot create private pipe");
}
Endpoint::~Endpoint() {
    CloseHandle(handle);
}
void Endpoint::reset() {
    DisconnectNamedPipe(handle);
    connected = busy = false;
    sent = 0;
    incoming.clear();
    outgoing.clear();
}
void Endpoint::reply(std::string data) {
    if (data.size() > outputLimit - 1)
        data = R"({"error":"Response limit"})";
    outgoing = std::move(data);
    outgoing += '\n';
}
std::string Endpoint::poll() {
    if (!connected) {
        if (!ConnectNamedPipe(handle, nullptr)) {
            auto code = GetLastError();
            if (code != ERROR_PIPE_CONNECTED) {
                if (code == ERROR_NO_DATA)
                    reset();
                return {};
            }
        }
        connected = true;
        deadline = GetTickCount64() + 3000;
    }
    DWORD available = 0;
    if (GetTickCount64() >= deadline || !PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)) {
        reset();
        return {};
    }
    if (busy) {
        if (sent < outgoing.size()) {
            DWORD n = 0;
            if (!WriteFile(handle, outgoing.data() + sent,
                           DWORD(std::min<size_t>(65536, outgoing.size() - sent)), &n, nullptr)) {
                reset();
                return {};
            }
            sent += n;
        }
        return {};
    }
    if (!available)
        return {};
    if (available > inputLimit - incoming.size()) {
        reset();
        return {};
    }
    char chunk[8192];
    DWORD n = 0;
    if (!ReadFile(handle, chunk, std::min<DWORD>(available, sizeof chunk), &n, nullptr)) {
        reset();
        return {};
    }
    incoming.append(chunk, n);
    auto end = incoming.find('\n');
    if (end == incoming.npos)
        return {};
    if (end + 1 != incoming.size()) {
        reset();
        return {};
    }
    busy = true;
    return std::move(incoming);
}
std::string exchangeLocal(const std::string &id, std::string request, std::stop_token stop) {
    if (!valid(id) || request.size() >= inputLimit)
        throw std::runtime_error("Invalid endpoint or size");
    auto path = base + prefix() + id;
    auto deadline = GetTickCount64() + 3500;
    auto check = [&] {
        if (stop.stop_requested() || GetTickCount64() >= deadline)
            throw std::runtime_error("IPC timeout or cancellation");
    };
    Handle h{INVALID_HANDLE_VALUE};
    while (h.h == INVALID_HANDLE_VALUE) {
        check();
        h.h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                          SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr);
        if (h.h == INVALID_HANDLE_VALUE) {
            if (GetLastError() != ERROR_PIPE_BUSY)
                throw std::runtime_error("Application unavailable");
            Sleep(3);
        }
    }
    DWORD pid = 0, mode = PIPE_NOWAIT;
    if (!GetNamedPipeServerProcessId(h.h, &pid) || !id.starts_with(std::to_string(pid) + "-") ||
        !SetNamedPipeHandleState(h.h, &mode, nullptr, nullptr))
        throw std::runtime_error("Endpoint mismatch");
    request += '\n';
    DWORD n = 0;
    if (!WriteFile(h.h, request.data(), DWORD(request.size()), &n, nullptr) || n != request.size())
        throw std::runtime_error("IPC write failed");
    std::string result;
    for (;;) {
        check();
        char buffer[16384];
        if (!ReadFile(h.h, buffer, sizeof buffer, &n, nullptr)) {
            if (GetLastError() != ERROR_NO_DATA)
                throw std::runtime_error("Disconnected");
            Sleep(2);
            continue;
        }
        if (!n || n + result.size() > outputLimit)
            throw std::runtime_error("IPC size limit");
        result.append(buffer, n);
        if (result.back() == '\n')
            return result;
    }
}
} // namespace novaipc
