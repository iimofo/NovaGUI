#include "ipc.h"
#include "protocol.h"
#include <atomic>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <mutex>
#include <thread>
namespace {
using namespace novaipc;
const std::string current = "2026-07-28";
const J versions = {current, "2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"};
const J info = {{"name", "novagui-mcp"}, {"version", "2.0.0"}};
const J capabilities = {{"tools", {{"listChanged", false}}}};
std::mutex output;
void send(const J &message) {
    std::lock_guard lock(output);
    std::cout << message.dump() << '\n' << std::flush;
}
void error(J id, int code, std::string msg, J data = nullptr) {
    J e = {{"code", code}, {"message", msg}};
    if (!data.is_null())
        e["data"] = data;
    send({{"jsonrpc", "2.0"}, {"id", id}, {"error", e}});
}
void respond(J id, J result, bool modern) {
    if (modern) {
        result["resultType"] = "complete";
        result["_meta"]["io.modelcontextprotocol/serverInfo"] = info;
    }
    send({{"jsonrpc", "2.0"}, {"id", id}, {"result", result}});
}
void call(J id, std::string tool, J args, bool modern, std::stop_token stop) {
    J data;
    try {
        if (tool == "list_applications")
            data = {{"applications", applications()}};
        else {
            auto app = args.at("app").get<std::string>();
            J req = {{"version", 1}, {"tool", tool}, {"args", args}};
            data = parse(exchangeLocal(app, req.dump(), stop));
            if (!data.is_object())
                throw std::runtime_error("Malformed result");
        }
    } catch (...) {
        data = {{"error", "Application unavailable, disconnected or timed out"}};
    }
    if (stop.stop_requested())
        return;
    J blocks = J::array();
    if (data.contains("png")) {
        blocks.push_back({{"type", "image"}, {"mimeType", "image/png"}, {"data", data.at("png")}});
        data.erase("png");
    }
    blocks.push_back({{"type", "text"}, {"text", data.dump()}});
    respond(id, {{"content", blocks}, {"structuredContent", data}, {"isError", data.contains("error")}},
            modern);
}
struct Work {
    J id;
    std::atomic_bool done = false;
    std::jthread thread;
};
struct Server {
    bool handshake = false, ready = false;
    std::vector<std::unique_ptr<Work>> jobs;
    void process(std::string_view line) {
        J request;
        try {
            request = parse(line);
        } catch (...) {
            error(nullptr, -32700, "Parse error");
            return;
        }
        if (!request.is_object() || !request.contains("method") || !request["method"].is_string() ||
            !request.contains("jsonrpc") || request["jsonrpc"] != "2.0") {
            error(nullptr, -32600, "Invalid Request");
            return;
        }
        bool notification = !request.contains("id");
        J id = notification ? J(nullptr) : request.at("id");
        if (!notification && !id.is_string() && !id.is_number_integer()) {
            error(nullptr, -32600, "Invalid ID");
            return;
        }
        auto method = request["method"].get<std::string>();
        J params = request.contains("params") ? request.at("params") : J::object();
        if (notification) {
            if (method == "notifications/initialized" && handshake)
                ready = true;
            if (method == "notifications/cancelled" && params.contains("requestId"))
                for (auto &j : jobs)
                    if (j->id == params.at("requestId"))
                        j->thread.request_stop();
            return;
        }
        try {
            if (!params.is_object())
                throw std::invalid_argument("params");
            auto meta = params.value("_meta", J::object());
            const std::string versionKey = "io.modelcontextprotocol/protocolVersion";
            bool modern = meta.contains(versionKey);
            if (modern) {
                auto version = meta.at(versionKey).get<std::string>();
                if (version != current) {
                    error(id, -32022, "Unsupported protocol version",
                          {{"requested", version}, {"supported", versions}});
                    return;
                }
                if (!meta.at("io.modelcontextprotocol/clientCapabilities").is_object())
                    throw std::invalid_argument("capabilities");
            }
            if (method == "initialize") {
                auto version = params.at("protocolVersion").get<std::string>();
                if (!params.at("capabilities").is_object() || !params.at("clientInfo").is_object() ||
                    handshake)
                    throw std::invalid_argument("initialize");
                if (version == current ||
                    std::find(versions.begin(), versions.end(), version) == versions.end())
                    version = "2025-11-25";
                handshake = true;
                respond(id,
                        {{"protocolVersion", version}, {"capabilities", capabilities}, {"serverInfo", info}},
                        false);
            } else if (method == "server/discover" && modern) {
                respond(id,
                        {{"supportedVersions", versions},
                         {"capabilities", capabilities},
                         {"ttlMs", 0},
                         {"cacheScope", "private"}},
                        true);
            } else if (method == "ping")
                respond(id, J::object(), modern);
            else if (!modern && !ready)
                error(id, -32600, "Missing request metadata or initialization");
            else if (method == "tools/list") {
                if (params.contains("cursor"))
                    throw std::invalid_argument("cursor");
                J result = {{"tools", tools()}};
                if (modern) {
                    result["ttlMs"] = 0;
                    result["cacheScope"] = "private";
                }
                respond(id, result, modern);
            } else if (method == "tools/call") {
                auto name = params.at("name").get<std::string>();
                auto args = params.value("arguments", J::object());
                if (!validate(name, args))
                    throw std::invalid_argument("arguments");
                std::erase_if(jobs, [](auto &p) { return p->done.load(); });
                if (jobs.size() >= 8) {
                    error(id, -32000, "Server busy");
                    return;
                }
                for (auto &job : jobs)
                    if (job->id == id) {
                        error(id, -32600, "Duplicate active id");
                        return;
                    }
                auto work = std::make_unique<Work>();
                auto ptr = work.get();
                ptr->id = id;
                ptr->thread = std::jthread([=](std::stop_token stop) {
                    call(id, name, args, modern, stop);
                    ptr->done = true;
                });
                jobs.push_back(std::move(work));
            } else
                error(id, -32601, "Method not found");
        } catch (...) {
            error(id, -32602, "Invalid params");
        }
    }
};
} // namespace
int main() {
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cerr << "novagui-mcp stdio ready (" << current << ")\n";
    Server server;
    std::string line;
    int ch;
    while ((ch = std::cin.get()) != EOF) {
        if (ch != '\n') {
            if (line.size() <= novaipc::inputLimit)
                line += char(ch);
            continue;
        }
        if (line.size() > novaipc::inputLimit)
            error(nullptr, -32600, "Message too large");
        else
            server.process(line);
        line.clear();
    }
    for (auto &j : server.jobs)
        j->thread.join();
}
