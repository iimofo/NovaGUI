#pragma once
#include <cstdint>
#include <stop_token>
#include <string>
#include <vector>
namespace novaipc {
constexpr size_t inputLimit = 65536, outputLimit = 4 * 1024 * 1024;
std::vector<std::string> applications();
std::string exchangeLocal(const std::string &id, std::string request, std::stop_token stop);
class Endpoint {
    void *handle = nullptr;
    std::string incoming, outgoing;
    size_t sent = 0;
    unsigned long long deadline = 0;
    bool connected = false, busy = false;
    void reset();

  public:
    std::string id;
    Endpoint();
    ~Endpoint();
    Endpoint(const Endpoint &) = delete;
    std::string poll();
    void reply(std::string data);
};
} // namespace novaipc
