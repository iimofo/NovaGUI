#pragma once

namespace tinygui {
struct Point { float x, y; };
struct Rect { float x, y, width, height; };

enum class LayoutDirection { LTR, RTL };

// Resolve one leading inset without changing the paragraph direction of its contents.
inline float leadingX(float left, float width, float inset, float itemWidth, LayoutDirection direction) {
    return direction == LayoutDirection::RTL ? left + width - inset - itemWidth : left + inset;
}

} // namespace tinygui
