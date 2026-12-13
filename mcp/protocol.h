#pragma once
#include <nlohmann/json.hpp>
namespace novaipc {
using J = nlohmann::json;
J parse(std::string_view bytes);
const J &tools();
bool validate(const std::string &name, const J &args);
bool mutates(const std::string &name);
} // namespace novaipc
