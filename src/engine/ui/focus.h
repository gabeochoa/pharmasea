
#pragma once

#include <memory>
#include <set>

#include "../input_helper.h"
#include "../simulated_input/input_injector.h"
#include "ui_context.h"
#include "widget.h"

namespace ui {

extern std::shared_ptr<ui::UIContext> context;

namespace focus {
constexpr int ROOT_ID = -1;
constexpr int FAKE_ID = -2;
extern int focus_id;
extern int last_processed;
extern int hot_id;
extern int active_id;
extern MouseInfo mouse_info;

extern std::set<int> ids;

inline bool is_mouse_inside(const Rectangle& rect) {
    auto mouse = mouse_info.pos;
    return mouse.x >= rect.x && mouse.x <= rect.x + rect.width &&
           mouse.y >= rect.y && mouse.y <= rect.y + rect.height;
}

inline bool is_mouse_down_in_box(const Rectangle& rect) {
    return is_mouse_inside(rect) && mouse_info.leftDown;
}

inline int get() { return focus_id; }
inline void set(int id) { focus_id = id; }
inline bool matches(int id) { return get() == id; }
inline bool up_for_grabs() { return matches(ROOT_ID); }
inline void try_to_grab(const Widget& widget) {
    ids.insert(widget.id);
    if (up_for_grabs()) {
        set(widget.id);
    }
}
inline void set_previous() { focus_id = last_processed; }

inline void set_hot(int id) { hot_id = id; }
inline void set_active(int id) { active_id = id; }
inline bool is_hot(int id) { return hot_id == id; }
inline bool is_active(int id) { return active_id == id; }
inline bool is_active_or_hot(int id) { return is_hot(id) || is_active(id); }
inline bool is_active_and_hot(int id) { return is_hot(id) && is_active(id); }
inline bool was_last(int id) { return id == last_processed; }

inline void active_if_mouse_inside(const Widget& widget,
                                   std::optional<Rectangle> view = {}) {
    bool inside =
        is_mouse_inside(view.has_value() ? view.value() : widget.get_rect());
    if (inside) {
        set_hot(widget.id);
        if (is_active(ROOT_ID) && mouse_info.leftDown) {
            set_active(widget.id);
        }
    }
}

inline bool is_mouse_click(const Widget& widget) {
    // If there's a pending injected click and widget is active_and_hot,
    // release it now so we can detect the click
    // This allows active_if_mouse_inside to see leftDown=true (set widget as
    // active), then is_mouse_click to see leftDown=false (detect the click)
    if (ah_injector::detail::mouse.active && mouse_info.leftDown &&
        is_active_and_hot(widget.id)) {
        input_injector::release_scheduled_click();
        if (ah_injector::detail::mouse.auto_release) {
            ah_injector::detail::mouse.left_down = false;
            ah_injector::detail::mouse.auto_release = false;
            ah_injector::detail::mouse.just_released = true;
        }
        if (!ah_injector::detail::mouse.left_down) {
            mouse_info.leftDown = false;
        }
    }

    bool let_go_of_mouse = !mouse_info.leftDown;
    bool was_click = let_go_of_mouse && is_active_and_hot(widget.id);
    if (was_click) {
        ui::sounds::select();
    }
    return was_click;
}

inline void handle_tabbing(const Widget& widget) {
    // TODO How do we handle something that wants to use
    // Widget Value Down/Up to control the value?
    // Do we mark the widget type with "nextable"? (tab will always work but
    // not very discoverable
    if (matches(widget.id)) {
        bool widget_next = context->pressed(InputName::WidgetNext);
        bool value_down = context->pressed(InputName::ValueDown);
        if (widget_next || value_down) {
            // Consume the input so other widgets don't also respond to it
            if (widget_next) {
                input_helper::consume_pressed(InputName::WidgetNext);
            }
            if (value_down) {
                input_helper::consume_pressed(InputName::ValueDown);
            }
            set(ROOT_ID);
            if (context->is_held_down(InputName::WidgetMod)) {
                set(last_processed);
            }
        }
        if (context->pressed(InputName::ValueUp)) {
            input_helper::consume_pressed(InputName::ValueUp);
            set(last_processed);
        }
        if (context->pressed(InputName::WidgetBack)) {
            input_helper::consume_pressed(InputName::WidgetBack);
            set(last_processed);
        }
    }
    // before any returns
    last_processed = widget.id;
}

inline void reset() {
    focus_id = ROOT_ID;
    last_processed = ROOT_ID;

    hot_id = ROOT_ID;
    active_id = ROOT_ID;
    ids.clear();
}

inline void begin() {
    mouse_info = get_mouse_info();
    hot_id = ROOT_ID;
    WIDGET_ID = 0;
}

inline void end() {
    if (up_for_grabs()) return;

    if (mouse_info.leftDown) {
        if (is_active(ROOT_ID)) {
            set_active(FAKE_ID);
        }
    } else {
        set_active(ROOT_ID);
    }

    if (!ids.contains(focus_id)) {
        focus_id = ROOT_ID;
    }
    ids.clear();
}

}  // namespace focus
}  // namespace ui
