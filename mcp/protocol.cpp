#include "protocol.h"
#include <cmath>
#include <set>
namespace novaipc {
J parse(std::string_view bytes) {
    std::vector<std::set<std::string>> keys;
    return J::parse(bytes, [&](int depth, J::parse_event_t event, J &v) {
        if (depth > 20)
            throw std::invalid_argument("Too deep");
        if (event == J::parse_event_t::object_start)
            keys.emplace_back();
        if (event == J::parse_event_t::object_end)
            keys.pop_back();
        if (event == J::parse_event_t::key && !keys.back().insert(v.get<std::string>()).second)
            throw std::invalid_argument("Duplicate key");
        return true;
    });
}
bool mutates(const std::string &name) {
    return name == "click_widget" || name == "set_widget_value" || name == "type_text" ||
           name == "focus_widget" || name == "scroll_container" || name == "set_theme_token";
}
const J &tools() {
    static J result = [] {
        J list = J::array();
        auto add = [&](std::string name, std::string desc, std::initializer_list<std::string> fields) {
            J properties = J::object(), required = J::array();
            for (auto f : fields) {
                required.push_back(f);
                if (f == "delta" || f == "amount")
                    properties[f] = {{"type", "number"}, {"minimum", -1000000}, {"maximum", 1000000}};
                else if (f == "value")
                    properties[f] = {{"type", J::array({"number", "string"})}, {"maxLength", 4096}};
                else
                    properties[f] = {
                        {"type", "string"}, {"minLength", 1}, {"maxLength", f == "text" ? 4096 : 128}};
            }
            J schema = {{"type", "object"},
                        {"properties", properties},
                        {"required", required},
                        {"additionalProperties", false}};
            if (fields.size() == 0)
                schema.erase("required");
            list.push_back({{"name", name},
                            {"description", desc},
                            {"inputSchema", schema},
                            {"outputSchema", {{"type", "object"}}},
                            {"annotations", {{"readOnlyHint", !mutates(name)}, {"openWorldHint", false}}}});
        };
        add("list_applications", "Discover explicitly opted-in local NovaGUI instance IDs.", {});
        add("get_widget_tree", "Read the current semantic tree including visible virtual rows.", {"app"});
        add("find_widget", "Find visible widgets by accessible name substring or role.", {"app", "query"});
        add("inspect_widget", "Inspect a decimal string widget ID.", {"app", "id"});
        add("click_widget", "Invoke an enabled visible semantic control by ID.", {"app", "id"});
        add("set_widget_value", "Set a text field or in-range slider.", {"app", "id", "value"});
        add("type_text", "Insert UTF-8 text at the field selection.", {"app", "id", "text"});
        add("focus_widget", "Request keyboard focus.", {"app", "id"});
        add("scroll_container", "Scroll by logical pixels.", {"app", "id", "delta"});
        add("capture_frame", "Capture only the opted-in framebuffer as PNG.", {"app"});
        add("inspect_layout", "Inspect clipping, bounds and spacing.", {"app", "id"});
        add("inspect_theme", "Read semantic theme tokens.", {"app"});
        add("set_theme_token", "Set one theme metric or RGBA channel by dotted name.",
            {"app", "token", "amount"});
        add("get_render_stats", "Read last frame CPU, GPU and drawing counters.", {"app"});
        add("inspect_accessibility", "Report duplicate IDs, missing labels and clipped controls.", {"app"});
        add("run_ui_test",
            "Assert a named widget state: enabled, disabled, selected, focused, visible or blocked.",
            {"app", "id", "expect"});
        return list;
    }();
    return result;
}
bool validate(const std::string &name, const J &args) {
    if (!args.is_object())
        return false;
    for (auto &tool : tools())
        if (tool["name"] == name) {
            auto &fields = tool["inputSchema"]["properties"];
            if (args.size() != fields.size())
                return false;
            for (auto &[k, v] : args.items()) {
                if (!fields.contains(k))
                    return false;
                if (v.is_number()) {
                    double x = v.get<double>();
                    if (!std::isfinite(x) || std::abs(x) > 1e6 ||
                        (k != "delta" && k != "value" && k != "amount"))
                        return false;
                } else if (v.is_string()) {
                    auto &x = v.get_ref<const std::string &>();
                    if (k == "delta" || k == "amount" || x.size() > fields[k]["maxLength"].get<size_t>() ||
                        x.find(char(0)) != x.npos || (x.empty() && k != "value"))
                        return false;
                    if (k == "id" && (x.size() > 20 || x.find_first_not_of("0123456789") != x.npos))
                        return false;
                } else
                    return false;
            }
            return true;
        }
    return false;
}
} // namespace novaipc
