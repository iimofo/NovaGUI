#pragma once

#include "novagui/input.h"
#include "novagui/renderer.h"
#include <algorithm>
#include <unordered_set>

namespace tinygui::detail {
enum class InputLayer { Content, Popup, Menu, Modal };
enum class EventKind { Key, Text, Press, Release, Scroll, Context };
struct InputEvent {
    EventKind kind;
    int value = 0, modifiers = 0;
    float x = 0, y = 0;
    double when = 0;
    WidgetId target = 0;
    bool consumed = false;
    float scrollX = 0, scrollY = 0;
};

struct FocusEntry {
    WidgetId id;
    Rect hit;
    InputLayer layer;
};

struct InputRouter {
    WidgetId focus = 0, capture = 0, popup = 0;
    WidgetId savedFocus = 0, lastClick = 0;
    double lastClickTime = -1;
    float lastClickX = 0, lastClickY = 0;
    InputLayer layer = InputLayer::Content, priority = InputLayer::Content;
    std::vector<FocusEntry> previous, current;
    std::unordered_set<WidgetId> submitted;
    std::vector<InputEvent> pending, frame;
    bool pointerFocus = false;
    bool syntheticConsumed = false;
    bool popupSeen = false;

    void begin(bool modal, bool menu);
    void finish(bool held);
    void registerFocus(WidgetId id, Rect hit);
    bool permitted(InputLayer target, WidgetId id = 0) const;
    void openPopup(WidgetId id);
    void closePopup();
    void modalOpened();
    void modalClosed();
    bool takeKey(WidgetId id, int key);
};
}
