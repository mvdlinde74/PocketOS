#include "pocketos/internal.h"
#include "pocketos/gui.h"

#include <stdio.h>
#include <stdlib.h>

namespace pocketos {
namespace {

constexpr int MAX_VISIBLE_QUICK_ACTIONS = 4;

void fit_shell_text(Graphics& graphics, const char* value, int max_width,
                    char* output, size_t output_size) {
    str_copy(output, output_size, value);
    if (graphics.text_width(output, 1) <= max_width) return;

    constexpr const char* ELLIPSIS = "...";
    const int ellipsis_width = graphics.text_width(ELLIPSIS, 1);
    size_t length = strlen(output);
    while (length > 0) {
        output[--length] = 0;
        if (graphics.text_width(output, 1) + ellipsis_width <= max_width) {
            strncat(output, ELLIPSIS, output_size - strlen(output) - 1);
            return;
        }
    }
    output[0] = 0;
}

float quick_action_value(PocketOSAppContext& context,
                         PocketOSQuickAction& action) {
    return action.value ? action.value(context) : action.minimum;
}

void invoke_quick_action(PocketOSAppContext& context, void* user) {
    auto* action = static_cast<PocketOSQuickAction*>(user);
    if (action && action->invoke) action->invoke(context);
    context.beep(820, 18);
    context.invalidate();
}

void set_quick_action(PocketOSAppContext& context, float value, void* user) {
    auto* action = static_cast<PocketOSQuickAction*>(user);
    if (action && action->set_value) action->set_value(context, value);
    context.beep(820, 18);
    context.invalidate();
}

class QuickActionCard final : public PocketGUIObject {
public:
    QuickActionCard(): PocketGUIObject({}) {}

    void configure(PocketGUIRect bounds, PocketOSQuickAction* action) {
        set_bounds(bounds);
        action_ = action;
    }

    void render(PocketOSAppContext& context) override {
        if (!visible_ || !action_) return;
        context.gui_panel(bounds_.x, bounds_.y, bounds_.w, bounds_.h, 20, true);
        context.text(bounds_.x + 16, bounds_.y + 8, 1,
                     context.theme_color(2), action_->id);
        const char* description = action_->description ? action_->description : "";
        if (action_->kind != PocketOSQuickActionKind::Button) {
            context.text(bounds_.x + 16, bounds_.y + 43, 1,
                         context.theme_color(3), description);
        }

        if (action_->kind == PocketOSQuickActionKind::Toggle) {
            PocketGUIToggle toggle(toggle_bounds(),
                                   quick_action_value(context, *action_) >= 0.5f,
                                   set_quick_action, action_);
            toggle.render(context);
        } else if (action_->kind == PocketOSQuickActionKind::Slider) {
            char range[28];
            snprintf(range, sizeof(range), "%.0f - %.0f%s", action_->minimum,
                     action_->maximum, action_->units ? action_->units : "");
            context.text(bounds_.x + bounds_.w - 16 - context.text_width(range, 1),
                         bounds_.y + 8, 1, context.theme_color(2), range);
            PocketGUISlider slider(slider_bounds(),
                                   quick_action_value(context, *action_),
                                   action_->minimum, action_->maximum,
                                   action_->step, set_quick_action, action_);
            slider.render(context);
        } else {
            PocketGUIButton button(button_bounds(), description,
                                   invoke_quick_action, action_);
            button.render(context);
        }
    }

    bool event(PocketOSAppContext& context,
               const PocketOSEvent& event) override {
        if (!visible_ || !action_) return false;
        if (action_->kind == PocketOSQuickActionKind::Toggle) {
            PocketGUIToggle toggle(toggle_bounds(),
                                   quick_action_value(context, *action_) >= 0.5f,
                                   set_quick_action, action_);
            return toggle.event(context, event);
        }
        if (action_->kind == PocketOSQuickActionKind::Slider) {
            PocketGUISlider slider(slider_bounds(),
                                   quick_action_value(context, *action_),
                                   action_->minimum, action_->maximum,
                                   action_->step, set_quick_action, action_);
            return slider.event(context, event);
        }
        PocketGUIButton button(button_bounds(),
                               action_->description ? action_->description : "",
                               invoke_quick_action, action_);
        return button.event(context, event);
    }

private:
    PocketGUIRect toggle_bounds() const {
        return {bounds_.x + 16, bounds_.y + 80, bounds_.w - 32, 36};
    }

    PocketGUIRect slider_bounds() const {
        return {bounds_.x + 16, bounds_.y + 74, bounds_.w - 32, 54};
    }

    PocketGUIRect button_bounds() const {
        return {bounds_.x + 16, bounds_.y + 57, bounds_.w - 32, 54};
    }

    PocketOSQuickAction* action_ = nullptr;
};

void build_quick_action_view(PocketOSAppContext& context, PocketOSApp& app,
                             PocketGUIContainer& root,
                             QuickActionCard* cards) {
    int count = app.quick_actions ? app.quick_action_count : 0;
    if (count > MAX_VISIBLE_QUICK_ACTIONS) count = MAX_VISIBLE_QUICK_ACTIONS;
    int y = 78;
    for (int i = 0; i < count; ++i) {
        int height = 124;
        if (app.quick_actions[i].kind == PocketOSQuickActionKind::Slider) {
            height = 138;
        } else if (app.quick_actions[i].kind == PocketOSQuickActionKind::Button) {
            height = 122;
        }
        cards[i].configure({0, 0, context.width() - 36, height},
                           &app.quick_actions[i]);
        root.add_child(cards[i], 18, y, PocketGUIAlign::NorthWest);
        y += height + 12;
    }
}

void set_quick_actions_open(PocketOS& os, bool open) {
    auto* state = S(&os);
    if (!state->app_count || !state->apps[state->current_app].quick_actions ||
        !state->apps[state->current_app].quick_action_count) {
        open = false;
    }
    if (state->quick_actions_open == open) return;
    state->quick_actions_open = open;
    os.invalidate();
    os.app_beep(open ? 900 : 680, 18);
}

void switch_app(PocketOS& os, int next) {
    auto* state = S(&os);
    if (!state->app_count) return;
    if (next < 0) next = static_cast<int>(state->app_count) - 1;
    if (next >= static_cast<int>(state->app_count)) next = 0;
    if (next == state->current_app) return;
    PocketOSAppContext old_context(&os, state->apps[state->current_app].id);
    if (state->apps[state->current_app].exit) {
        state->apps[state->current_app].exit(old_context);
    }
    state->quick_actions_open = false;
    state->current_app = next;
    PocketOSAppContext new_context(&os, state->apps[next].id);
    if (state->apps[next].init) state->apps[next].init(new_context);
    os.invalidate();
    os.app_beep(820, 16);
}

void render_quick_actions(PocketOS& os) {
    auto* state = S(&os);
    PocketOSApp& app = state->apps[state->current_app];
    PocketOSAppContext context(&os, app.id);
    context.gui_page("CONTROLS", app.id);

    PocketGUIContainer root({0, 0, context.width(), context.height()});
    QuickActionCard cards[MAX_VISIBLE_QUICK_ACTIONS];
    build_quick_action_view(context, app, root, cards);
    root.render(context);

    const char* hint = "SWIPE UP TO RETURN";
    context.text((context.width() - context.text_width(hint, 1)) / 2,
                 context.height() - context.text_height() - 5,
                 1, context.theme_color(2), hint);
}

bool dispatch_quick_action_event(PocketOS& os, const PocketOSEvent& event) {
    auto* state = S(&os);
    PocketOSApp& app = state->apps[state->current_app];
    PocketOSAppContext context(&os, app.id);
    PocketGUIContainer root({0, 0, context.width(), context.height()});
    QuickActionCard cards[MAX_VISIBLE_QUICK_ACTIONS];
    build_quick_action_view(context, app, root, cards);
    return root.event(context, event);
}

} // namespace

void dispatch_shell_event(PocketOS& os, const PocketOSEvent& event) {
    auto* state = S(&os);
    if (!state->app_count) return;

    if (state->quick_actions_open) {
        if (event.type == PocketOSEventType::SwipeUp) {
            set_quick_actions_open(os, false);
        } else {
            dispatch_quick_action_event(os, event);
        }
        return;
    }

    PocketOSApp& app = state->apps[state->current_app];
    if (event.type == PocketOSEventType::SwipeDown &&
        app.quick_action_count > 0) {
        set_quick_actions_open(os, true);
        return;
    }

    PocketOSAppContext context(&os, app.id);
    if (app.event && app.event(context, event)) {
        os.invalidate();
        return;
    }
    if (event.type == PocketOSEventType::SwipeLeft) {
        switch_app(os, state->current_app + 1);
    } else if (event.type == PocketOSEventType::SwipeRight) {
        switch_app(os, state->current_app - 1);
    }
}

void update_shell(PocketOS& os) {
    auto* state = S(&os);
    const uint32_t now = os.clock_millis();
    const bool down = state->hw.touching;
    if (down) {
        state->last_x = state->hw.touch_x;
        state->last_y = state->hw.touch_y;
    }
    if (down && !state->previous_touch) {
        state->start_x = state->last_x;
        state->start_y = state->last_y;
        state->gesture_started_ms = now;
    }
    if (!down && state->previous_touch) {
        const int dx = state->last_x - state->start_x;
        const int dy = state->last_y - state->start_y;
        PocketOSEvent event;
        event.x = state->last_x;
        event.y = state->last_y;
        event.dx = dx;
        event.dy = dy;
        event.duration_ms = now - state->gesture_started_ms;
        if (event.duration_ms < 650 && abs(dx) < 35 && abs(dy) < 35) {
            event.type = PocketOSEventType::Tap;
        } else if (abs(dx) > abs(dy)) {
            event.type = dx < 0 ? PocketOSEventType::SwipeLeft
                                : PocketOSEventType::SwipeRight;
        } else {
            event.type = dy < 0 ? PocketOSEventType::SwipeUp
                                : PocketOSEventType::SwipeDown;
        }
        dispatch_shell_event(os, event);
    }
    state->previous_touch = down;

    if (state->hw.button_left_count != state->old_left_count) {
        state->old_left_count = state->hw.button_left_count;
        if (state->quick_actions_open) set_quick_actions_open(os, false);
        else switch_app(os, state->current_app - 1);
    }
    if (state->hw.button_right_count != state->old_right_count) {
        state->old_right_count = state->hw.button_right_count;
        if (state->app_count == 1) {
            set_quick_actions_open(os, !state->quick_actions_open);
        } else {
            switch_app(os, state->current_app + 1);
        }
    }
}

void render_shell_overlay(PocketOS& os) {
    auto* state = S(&os);
    if (state->quick_actions_open) render_quick_actions(os);
    if (!state->alert_active) return;

    const uint32_t age = os.clock_millis() - state->alert_start;
    if (age >= state->alert_duration) {
        state->alert_active = false;
        return;
    }
    auto& graphics = state->graphics;
    const int y = 16;
    const uint16_t background = mix565(
        os.theme_color(ThemeBackgroundHigh),
        state->alert_accent ? state->alert_accent
                            : os.theme_color(ThemeAccentHigh), 35);
    constexpr int alert_height = 112;
    graphics.round_rect(18, y, graphics.width() - 36, alert_height, 24,
                        background, true);
    char title[32];
    char message[64];
    fit_shell_text(graphics, state->alert_title, graphics.width() - 68,
                   title, sizeof(title));
    fit_shell_text(graphics, state->alert_message, graphics.width() - 68,
                   message, sizeof(message));
    graphics.text(34, y + 12, 1, os.theme_color(ThemeStandardHigh),
                  title);
    graphics.text(34, y + 61, 1, os.theme_color(ThemeStandardLow),
                  message);
    os.invalidate();
}

} // namespace pocketos
