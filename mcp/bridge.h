#pragma once
#include "novagui/design.h"
#include "novagui/semantics.h"
#include <functional>
#include <memory>
namespace tinygui::mcp {
enum class Mode { ReadOnly, Interactive };
class Bridge {
    struct Impl;
    std::unique_ptr<Impl> p;

  public:
    explicit Bridge(Mode mode, std::function<bool(sem::Id)> permitted = {});
    ~Bridge();
    // Call on the GLFW thread before beginFrame.
    void pump(ui::Theme &theme);
};
} // namespace tinygui::mcp
