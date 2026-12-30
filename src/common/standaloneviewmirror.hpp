#pragma once
#include "standalone_application.hpp"

#include "ui_navigation.hpp"

namespace ui {

class StandaloneViewMirror : public NavigationView {
   public:
    StandaloneViewMirror(ui::Context& context, const ui::Rect parent_rect)
        : ui::NavigationView(context, parent_rect) {
        set_style(ui::Theme::getInstance()->bg_darker);
    }

    void focus() override {
        if (view_stack.size() > 0 && view_stack.back().view) {
            view_stack.back().view->focus();
        }
    }

    void on_framesync() {
        if (view_stack.size() > 0 && view_stack.back().view) {
            view_stack.back().view->on_framesync();
        }
    }

    void on_baseband_event() {
        if (view_stack.size() > 0 && view_stack.back().view) {
            view_stack.back().view->on_baseband_event();
        }
    }
};

}  // namespace ui

extern ui::StandaloneViewMirror* standaloneViewMirror;
extern ui::Context* context;