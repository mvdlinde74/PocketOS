#pragma once

#include <stddef.h>
#include <stdint.h>

#include "pocketos/resource.h"
#include "pocketos/settings.h"

class PocketOS;

enum class PocketOSValueType : uint8_t { Empty, Bool, Int, Float, String };

struct PocketOSValue {
    PocketOSValueType type = PocketOSValueType::Empty;
    union { bool b; int32_t i; float f; };
    char s[40] = {};

    static PocketOSValue boolean(bool value);
    static PocketOSValue integer(int32_t value);
    static PocketOSValue real(float value);
    static PocketOSValue string(const char* value);
};

enum class PocketOSSettingType : uint8_t { Bool, Int, Float };
// Settings are deliberately plain typed metadata over stable app-owned
// storage. PocketGUI can render them and the Core REPL can enumerate/get/set
// them without either subsystem knowing an application's implementation.
struct PocketOSSetting {
    const char* key = nullptr;
    const char* label = nullptr;
    PocketOSSettingType type = PocketOSSettingType::Bool;
    void* storage = nullptr;
    float minimum = 0.0f;
    float maximum = 1.0f;
    float step = 1.0f;
    const char* units = "";
};

enum class PocketOSEventType : uint8_t { Tap, SwipeLeft, SwipeRight, SwipeUp, SwipeDown };
struct PocketOSEvent {
    PocketOSEventType type = PocketOSEventType::Tap;
    int16_t x = 0;
    int16_t y = 0;
    int16_t dx = 0;
    int16_t dy = 0;
    uint32_t duration_ms = 0;
};

struct PocketOSListViewState {
    int selected = 0;
    float scroll = 0.0f;
    float target_scroll = 0.0f;
    int row_height = 56;
};
struct PocketOSListViewLayout {
    int first = 0;
    int last = -1;
    int top = 82;
    int bottom = 432;
    int row_height = 56;
    float scroll = 0.0f;
    int item_count = 0;
};

class PocketOSAppContext;
using PocketOSAppInitFn = void (*)(PocketOSAppContext&);
using PocketOSAppUpdateFn = void (*)(PocketOSAppContext&);
using PocketOSAppExitFn = void (*)(PocketOSAppContext&);
using PocketOSAppEventFn = bool (*)(PocketOSAppContext&, const PocketOSEvent&);
using PocketOSQuickActionFn = void (*)(PocketOSAppContext&);
using PocketOSQuickActionValueFn = float (*)(PocketOSAppContext&);
using PocketOSQuickActionSetFn = void (*)(PocketOSAppContext&, float);
enum class PocketOSQuickActionKind : uint8_t { Button, Toggle, Slider };

// Quick actions form the same shared control surface: the shell renders them,
// while `app quick` discovers and invokes the compiled descriptors through the
// public app catalogue.
struct PocketOSQuickAction {
    char id[9] = {};
    const char* description = nullptr;
    PocketOSImage icon = {};
    PocketOSQuickActionFn invoke = nullptr;
    PocketOSQuickActionKind kind = PocketOSQuickActionKind::Button;
    PocketOSQuickActionValueFn value = nullptr;
    PocketOSQuickActionSetFn set_value = nullptr;
    float minimum = 0.0f;
    float maximum = 1.0f;
    float step = 1.0f;
    const char* units = "";
};

struct PocketOSApp {
    char id[12] = {};
    const char* description = nullptr;
    PocketOSImage icon = {};
    PocketOSAppInitFn init = nullptr;
    PocketOSAppUpdateFn update = nullptr;
    PocketOSAppExitFn exit = nullptr;
    PocketOSAppEventFn event = nullptr;
    PocketOSQuickAction* quick_actions = nullptr;
    uint8_t quick_action_count = 0;
    PocketOSSetting* settings = nullptr;
    uint8_t setting_count = 0;
    uint16_t accent = 0;
    bool favourite = false;
};

// Applications see services + PocketGUI/graphics. They never see drivers or
// the platform ABI directly.
class PocketOSAppContext {
public:
    PocketOSAppContext(PocketOS* os, const char* app_id);

    bool service_bool(const char* service, const char* key, bool fallback = false) const;
    int service_int(const char* service, const char* key, int fallback = 0) const;
    float service_float(const char* service, const char* key, float fallback = 0.0f) const;
    const char* service_string(const char* service, const char* key, const char* fallback = "") const;
    void service_set_bool(const char* service, const char* key, bool value);
    void service_set_int(const char* service, const char* key, int value);
    void service_set_float(const char* service, const char* key, float value);
    void service_set_string(const char* service, const char* key, const char* value);

    uint32_t millis() const;
    uint32_t micros() const;
    uint16_t width() const;
    uint16_t height() const;
    int text_width(const char* value,PocketOSTextSize size) const;
    int text_height(PocketOSTextSize size=PocketOSTextSize::Normal) const;

    // PocketGUI
    void gui_page(const char* title, const char* subtitle = nullptr);
    void gui_panel(int x,int y,int w,int h,int radius=22,bool elevated=false);
    void gui_button(int x,int y,int w,int h,const char* label,bool pressed=false,bool selected=false);
    void gui_toggle(int x,int y,int w,bool on);
    void gui_progress(int x,int y,int w,float value,uint16_t accent=0,bool knob=false);
    void gui_metric(int x,int y,int w,int h,const char* label,const char* value,int style=0);
    void gui_list_row(int x,int y,int w,const char* left,const char* right=nullptr,bool selected=false);
    void gui_status_chip(int x,int y,const char* text,bool good=true);
    void gui_sparkline(int x,int y,int w,int h,const float* values,int count,uint16_t accent=0);
    void gui_gauge(int cx,int cy,int radius,float value,uint16_t accent=0);
    PocketOSListViewLayout gui_list_begin(PocketOSListViewState& state,const char* title,const char* subtitle,int item_count,int row_height=56);
    void gui_list_item(const PocketOSListViewLayout& layout,int index,const char* primary,const char* secondary=nullptr,const char* badge=nullptr,bool warning=false);
    void gui_list_end(const PocketOSListViewLayout& layout,const PocketOSListViewState& state);
    bool gui_list_event(PocketOSListViewState& state,const PocketOSEvent& event,int item_count);

    // Graphics engine. These all render into the Core-owned RGB565 framebuffer.
    void clear(uint16_t color);
    void pixel(int x,int y,uint16_t color);
    void line(int x0,int y0,int x1,int y1,uint16_t color);
    void rect(int x,int y,int w,int h,uint16_t color);
    void fill_rect(int x,int y,int w,int h,int radius,uint16_t color);
    void circle(int x,int y,int radius,uint16_t color);
    void fill_circle(int x,int y,int radius,uint16_t color);
    void triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t color);
    void fill_triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t color);
    void text(int x,int y,PocketOSTextSize size,uint16_t color,const char* value);
    void center_text(const char* value,int y,PocketOSTextSize size,uint16_t color);
    void draw_icon_chip(const PocketOSImage& image,int cx,int cy,int radius,
                        uint16_t circle_color,uint16_t icon_color,
                        int icon_size=32);
    void draw_image(const PocketOSImage& image,int x,int y,int scale=1,uint16_t mono_color=0xFFFF);
    void draw_image_scaled(const PocketOSImage& image,int x,int y,int width,int height,uint16_t mono_color=0xFFFF);

    uint16_t theme_color(int slot) const;
    uint16_t rgb565(uint8_t r,uint8_t g,uint8_t b) const;
    void beep(int hz=-1,int duration_ms=24);
    void alert(const char* title,const char* message,uint32_t duration_ms=3000,uint16_t accent=0);
    void animate(float& property,float target,uint32_t duration_ms,uint32_t delay_ms=0);
    bool launch_app(const char* app_id);
    void restart();
    int target_fps() const;
    void set_target_fps(int fps);
    bool animations_enabled() const;
    void set_animations_enabled(bool enabled);
    void invalidate();

    // Shared kernel REPL state. The hosted auxiliary window and REPL app use
    // this same bounded history; applications do not parse commands locally.
    bool repl_execute(const char* line);
    void repl_write(const char* line);
    size_t repl_output_count() const;
    const char* repl_output_line(size_t index) const;
    const char* repl_input() const;
    void repl_clear();

private:
    PocketOS* os_ = nullptr;
    const char* app_id_ = nullptr;
};

PocketOSApp* pocket_os_default_apps(size_t& count);
