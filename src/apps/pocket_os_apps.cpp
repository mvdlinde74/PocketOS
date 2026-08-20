#include "pocketos/gui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// ============================================================================
// PocketOS default applications
// ============================================================================
//
// This file intentionally remains one translation unit for now.  The target's
// pocket_os_settings.h decides which app implementations are compiled into the
// target image.  That makes tiny/screenshot targets possible without changing
// the application ABI or the Core.
// ============================================================================

namespace {

[[maybe_unused]] constexpr int BG0  = 0;
[[maybe_unused]] constexpr int BG1  = 1;
[[maybe_unused]] constexpr int STD0 = 2;
[[maybe_unused]] constexpr int STD1 = 3;
[[maybe_unused]] constexpr int ACC1 = 5;

// 32x32 1BPP is the standard PocketOS icon resource format.
static const uint32_t ICON_GENERIC[32] = {
    0,0,0x00FF0000,0x03FFC000,0x0700E000,0x0C003000,0x18001800,0x30000C00,
    0x20000400,0x60000600,0x40000200,0x40000200,0x40000200,0x40000200,
    0x40000200,0x40000200,0x40000200,0x40000200,0x40000200,0x40000200,
    0x40000200,0x40000200,0x60000600,0x20000400,0x30000C00,0x18001800,
    0x0C003000,0x0700E000,0x03FFC000,0x00FF0000,0,0
};
static PocketOSImage IMG_GENERIC{
    PocketOSImageType::Mono1Bpp, 32, 32, ICON_GENERIC
};

// ----------------------------------------------------------------------------
// VIDEO
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_VIDEO
constexpr uint16_t VIDEO_ACCENT = 0x07E0;
constexpr int VIDEO_HISTORY_SIZE = 48;
constexpr float VIDEO_GRAPH_MAX_MS = 40.0f;
static float VIDEO_FRAME_HISTORY[VIDEO_HISTORY_SIZE] = {};
static int VIDEO_HISTORY_HEAD = 0;

static float video_theme_value(PocketOSAppContext& c) {
    return c.service_bool("THEME", "dark") ? 1.0f : 0.0f;
}

static void video_theme_set(PocketOSAppContext& c, float value) {
    const bool dark = value >= 0.5f;
    if (dark != c.service_bool("THEME", "dark")) {
        c.service_set_bool("THEME", "toggle", true);
    }
    c.invalidate();
}

static float video_brightness_value(PocketOSAppContext& c) {
    return static_cast<float>(c.service_int("VIDEO", "brightness", 80));
}

static void video_brightness_set(PocketOSAppContext& c, float value) {
    c.service_set_int("VIDEO", "brightness", static_cast<int>(value));
    c.invalidate();
}

static PocketOSQuickAction VIDEO_Q[] = {
    {"THEME", "LIGHT / DARK", IMG_GENERIC, nullptr,
     PocketOSQuickActionKind::Toggle, video_theme_value, video_theme_set,
     0.0f, 1.0f, 1.0f, ""},
    {"BRIGHT", "BRIGHTNESS", IMG_GENERIC, nullptr,
     PocketOSQuickActionKind::Slider, video_brightness_value,
     video_brightness_set, 5.0f, 100.0f, 5.0f, "%"}
};

static void video_init(PocketOSAppContext&) {
    memset(VIDEO_FRAME_HISTORY, 0, sizeof(VIDEO_FRAME_HISTORY));
    VIDEO_HISTORY_HEAD = 0;
}

static void video_update(PocketOSAppContext& c) {
    c.gui_page("VIDEO", "DRIVER");

    const float fps = c.service_float("VIDEO", "fps");
    const float frame_ms = c.service_float("VIDEO", "frame_ms");
    VIDEO_FRAME_HISTORY[VIDEO_HISTORY_HEAD] = frame_ms;
    VIDEO_HISTORY_HEAD = (VIDEO_HISTORY_HEAD + 1) % VIDEO_HISTORY_SIZE;

    float graph[VIDEO_HISTORY_SIZE];
    for (int i = 0; i < VIDEO_HISTORY_SIZE; ++i) {
        const float sample = VIDEO_FRAME_HISTORY[
            (VIDEO_HISTORY_HEAD + i) % VIDEO_HISTORY_SIZE];
        graph[i] = fmaxf(0.0f, fminf(1.0f, sample / VIDEO_GRAPH_MAX_MS));
    }

    char fps_text[16];
    char frame_text[16];
    snprintf(fps_text, sizeof(fps_text), "%.1f", fps);
    snprintf(frame_text, sizeof(frame_text), "%.1f ms", frame_ms);

    c.gui_metric(18, 78, 160, 112, "FPS", fps_text, 2);
    c.gui_metric(190, 78, 160, 112, "LAST FRAME", frame_text, 1);
    pocketos::PocketGUIContainer captions({18, 202, c.width() - 36, 26});
    pocketos::PocketGUILabel history_label(
        {0, 0, 120, 26}, "FRAME TIME HISTORY", 1, c.theme_color(STD0));
    pocketos::PocketGUILabel max_label(
        {0, 0, 54, 26}, "40 MS MAX", 1, c.theme_color(STD0),
        pocketos::PocketGUITextAlign::Right);
    captions.add_child(history_label, 0, 0,
                       pocketos::PocketGUIAlign::NorthWest);
    captions.add_child(max_label, 0, 0,
                       pocketos::PocketGUIAlign::NorthEast);
    captions.render(c);
    c.gui_sparkline(18, 232, c.width() - 36, 190,
                    graph, VIDEO_HISTORY_SIZE, VIDEO_ACCENT);
}
#endif

// ----------------------------------------------------------------------------
// TIME
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_TIME
constexpr uint16_t TIME_ACCENT = 0x07FF;
static const uint32_t ICON_CLOCK[32] = {
    0,0,0,0,0x00180000,0x00FF0000,0x0381C000,0x06006000,0x0C003000,
    0x18001800,0x30000C00,0x20000400,0x60000600,0x40000200,0x40000200,
    0x40018200,0x4001C200,0x40004200,0x40002200,0x60001600,0x20000400,
    0x30000C00,0x18001800,0x0C003000,0x06006000,0x0381C000,0x00FF0000,
    0x00180000,0,0,0,0
};
static PocketOSImage IMG_CLOCK{
    PocketOSImageType::Mono1Bpp, 32, 32, ICON_CLOCK
};

static void time_update(PocketOSAppContext& c) {
    c.clear(c.theme_color(BG0));

    const char* time = c.service_string("DATETIME", "hhmm", "--:--");
    int scale = 11;
    const int chars = static_cast<int>(strlen(time));
    if (chars > 0 && chars * 6 * scale > c.width() - 18) {
        scale = (c.width() - 18) / (chars * 6);
    }
    if (scale < 1) scale = 1;

    c.center_text(time, (c.height() - 7 * scale) / 2,
                  scale, c.theme_color(STD1));
    c.fill_rect(38, c.height() - 38, c.width() - 76, 5, 3,
                c.theme_color(ACC1));
}
#endif

// ----------------------------------------------------------------------------
// LEVEL
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_LEVEL
constexpr uint16_t LEVEL_ACCENT = 0x07E0;
static float LEVEL_ROLL_ZERO = 0.0f;
static float LEVEL_PITCH_ZERO = 0.0f;

static void level_zero(PocketOSAppContext& c) {
    LEVEL_ROLL_ZERO = c.service_float("ORIENT", "roll");
    LEVEL_PITCH_ZERO = c.service_float("ORIENT", "pitch");
    c.beep(820, 20);
}

static PocketOSQuickAction LEVEL_Q[] = {
    {"ZERO", "Zero current angle", IMG_GENERIC, level_zero}
};

static void level_update(PocketOSAppContext& c) {
    c.gui_page("LEVEL", "ORIENTATION");

    const float roll = c.service_float("ORIENT", "roll") - LEVEL_ROLL_ZERO;
    const float pitch = c.service_float("ORIENT", "pitch") - LEVEL_PITCH_ZERO;

    char roll_text[16];
    char pitch_text[16];
    snprintf(roll_text, sizeof(roll_text), "%+.1f", roll);
    snprintf(pitch_text, sizeof(pitch_text), "%+.1f", pitch);

    c.gui_metric(18, 78, 160, 92, "ROLL", roll_text, 1);
    c.gui_metric(190, 78, 160, 92, "PITCH", pitch_text, 1);

    const int cx = c.width() / 2;
    const int cy = 307;
    const int radius = 103;
    c.gui_panel(54, 190, 260, 232, 30, false);
    c.circle(cx, cy, radius, c.theme_color(STD0));
    c.line(cx - radius, cy, cx + radius, cy, c.theme_color(BG1));
    c.line(cx, cy - radius, cx, cy + radius, c.theme_color(BG1));

    const int bx = cx + static_cast<int>(fmaxf(-78, fminf(78, roll * 1.18f)));
    const int by = cy + static_cast<int>(fmaxf(-78, fminf(78, pitch * 1.18f)));
    c.fill_circle(bx, by, 25, c.theme_color(ACC1));
    c.fill_circle(bx - 6, by - 6, 6, c.rgb565(255, 255, 255));
}
#endif

// ----------------------------------------------------------------------------
// POWER
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_POWER
constexpr uint16_t POWER_ACCENT = 0x07E0;
static void power_update(PocketOSAppContext& c) {
    c.gui_page("POWER", "BATTERY");

    const int percent = c.service_int("POWER", "percent");
    const int millivolts = c.service_int("POWER", "mv");
    const bool charging = c.service_bool("POWER", "charging");

    char percent_text[12];
    char voltage_text[16];
    snprintf(percent_text, sizeof(percent_text), "%d%%", percent);
    snprintf(voltage_text, sizeof(voltage_text), "%.2fV", millivolts / 1000.0f);

    c.gui_metric(18, 82, c.width() - 36, 122,
                 "BATTERY", percent_text, charging ? 3 : 2);
    c.gui_progress(42, 245, c.width() - 84, percent / 100.0f, 0, true);
    c.gui_metric(18, 302, 160, 100, "VOLTAGE", voltage_text, 0);
    c.gui_metric(190, 302, 160, 100, "STATE",
                 charging ? "CHARGE" : "BATTERY", charging ? 3 : 0);
}
#endif

// ----------------------------------------------------------------------------
// AIR
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_AIR
constexpr uint16_t AIR_ACCENT = 0x55BF;
static bool AIR_WAS_SCANNING = false;

static void air_scan(PocketOSAppContext& c) {
    c.service_set_bool("NETWORK", "scan_request", true);
    AIR_WAS_SCANNING = true;
    c.beep(920, 18);
}

static PocketOSQuickAction AIR_Q[] = {
    {"SCAN", "Scan WiFi", IMG_GENERIC, air_scan}
};

static void air_update(PocketOSAppContext& c) {
    c.gui_page("AIR", "NETWORK");

    const bool scanning = c.service_bool("NETWORK", "scanning");
    const int count = c.service_int("NETWORK", "count");
    const int rssi = c.service_int("NETWORK", "rssi");
    const char* ssid = c.service_string("NETWORK", "ssid", "-");

    if (AIR_WAS_SCANNING && !scanning) {
        AIR_WAS_SCANNING = false;
        char message[48];
        snprintf(message, sizeof(message), "%d found | %s", count, ssid);
        c.alert("WiFi scan complete", message, 3000, AIR_ACCENT);
    }

    char count_text[12];
    char rssi_text[16];
    snprintf(count_text, sizeof(count_text), "%d", count);
    snprintf(rssi_text, sizeof(rssi_text), "%d dBm", rssi);

    c.gui_metric(18, 82, 160, 100,
                 "NETWORKS", scanning ? "..." : count_text, 1);
    c.gui_metric(190, 82, 160, 100,
                 "SIGNAL", count ? rssi_text : "--", 0);
    c.gui_panel(18, 210, c.width() - 36, 108, 24, true);
    c.center_text(count ? ssid : "Tap to scan", 263,
                  count ? 2 : 3, c.theme_color(STD1));
    c.gui_button(70, 350, 228, 58,
                 scanning ? "SCANNING" : "SCAN", scanning, false);
}

static bool air_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap) return false;
    air_scan(c);
    return true;
}
#endif

// ----------------------------------------------------------------------------
// PERF
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_PERF
constexpr uint16_t PERF_ACCENT = 0x07E0;
static float FPS_HISTORY[24] = {};
static int FPS_HEAD = 0;

static void perf_update(PocketOSAppContext& c) {
    c.gui_page("PERF", "MONITOR");

    const float fps = c.service_float("SYSINFO", "fps");
    const int draw_us = c.service_int("SYSINFO", "draw_us");
    const int blit_us = c.service_int("SYSINFO", "blit_us");
    const int bytes = c.service_int("SYSINFO", "video_bytes");

    FPS_HISTORY[FPS_HEAD] = fps / 50.0f;
    FPS_HEAD = (FPS_HEAD + 1) % 24;

    float ordered[24];
    for (int i = 0; i < 24; ++i) {
        ordered[i] = FPS_HISTORY[(FPS_HEAD + i) % 24];
    }

    char fps_text[16];
    char draw_text[16];
    char blit_text[16];
    snprintf(fps_text, sizeof(fps_text), "%.1f", fps);
    snprintf(draw_text, sizeof(draw_text), "%dus", draw_us);
    snprintf(blit_text, sizeof(blit_text), "%dus", blit_us);

    c.gui_metric(18, 78, 104, 92, "FPS", fps_text, 2);
    c.gui_metric(132, 78, 104, 92, "DRAW", draw_text, 0);
    c.gui_metric(246, 78, 104, 92, "BLIT", blit_text, 0);
    c.gui_sparkline(18, 194, c.width() - 36, 130, ordered, 24, 0);

    char line[32];
    snprintf(line, sizeof(line), "VIDEO %d bytes", bytes);
    c.gui_list_row(18, 350, c.width() - 36, line, "RGB565", false);
}
#endif

// ----------------------------------------------------------------------------
// REGISTRY
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_REGISTRY
constexpr uint16_t REGISTRY_ACCENT = 0x07FF;
static PocketOSListViewState REG_LIST;

static void registry_update(PocketOSAppContext& c) {
    const int count = c.service_int("SYSREG", "count");
    auto view = c.gui_list_begin(REG_LIST, "REGISTRY", "INSPECTOR", count, 57);
    if (count <= 0) return;

    c.service_set_int("SYSREG", "view_start", view.first);
    for (int i = view.first; i <= view.last; ++i) {
        const int row = i - view.first;
        char key[24];

        snprintf(key, sizeof(key), "row%d_path", row);
        const char* path = c.service_string("SYSREG", key, "");
        snprintf(key, sizeof(key), "row%d_group", row);
        const char* group = c.service_string("SYSREG", key, "");
        snprintf(key, sizeof(key), "row%d_value", row);
        const char* value = c.service_string("SYSREG", key, "");

        c.gui_list_item(view, i, path, group, value, false);
    }
    c.gui_list_end(view, REG_LIST);
}

static bool registry_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    return c.gui_list_event(REG_LIST, event, c.service_int("SYSREG", "count"));
}
#endif

// ----------------------------------------------------------------------------
// LOG
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_LOG
constexpr uint16_t LOG_ACCENT = 0xFD20;
static PocketOSListViewState LOG_LIST;

static void log_update(PocketOSAppContext& c) {
    const int count = c.service_int("LOG", "count");
    auto view = c.gui_list_begin(LOG_LIST, "LOG", "SERVICE", count, 55);
    if (count <= 0) return;

    c.service_set_int("LOG", "view_offset", view.first);
    for (int i = view.first; i <= view.last; ++i) {
        char key[12];
        snprintf(key, sizeof(key), "view%d", i - view.first);
        c.gui_list_item(view, i, c.service_string("LOG", key, ""),
                        nullptr, nullptr, false);
    }
    c.gui_list_end(view, LOG_LIST);
}

static bool log_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    return c.gui_list_event(LOG_LIST, event, c.service_int("LOG", "count"));
}
#endif

// ----------------------------------------------------------------------------
// APP MANAGER
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_APPMGR
constexpr uint16_t APPMGR_ACCENT = 0xFFE0;
static PocketOSListViewState APP_LIST;

static void apps_update(PocketOSAppContext& c) {
    const int count = c.service_int("APPMGR", "count");
    auto view = c.gui_list_begin(APP_LIST, "APPS", "INSTALLED", count, 60);
    if (count <= 0) return;

    for (int i = view.first; i <= view.last; ++i) {
        char key[24];
        snprintf(key, sizeof(key), "item%d_id", i);
        const char* id = c.service_string("APPMGR", key, "?");
        snprintf(key, sizeof(key), "item%d_desc", i);
        const char* description = c.service_string("APPMGR", key, "");
        c.gui_list_item(view, i, id, description, nullptr, false);
    }
    c.gui_list_end(view, APP_LIST);
}

static bool apps_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    return c.gui_list_event(APP_LIST, event, c.service_int("APPMGR", "count"));
}
#endif

// ----------------------------------------------------------------------------
// THEME
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_THEME
constexpr uint16_t THEME_ACCENT = 0x55BF;
static void theme_update(PocketOSAppContext& c) {
    c.gui_page("THEME", "POCKETGUI");
    const bool dark = c.service_bool("THEME", "dark");
    c.gui_button(18, 90, 156, 62, "LIGHT", false, !dark);
    c.gui_button(194, 90, 156, 62, "DARK", false, dark);

    for (int i = 0; i < 6; ++i) {
        char key[8];
        snprintf(key, sizeof(key), "c%d", i);
        const uint16_t color = static_cast<uint16_t>(c.service_int("THEME", key));
        const int x = 58 + (i % 3) * 124;
        const int y = 220 + (i / 3) * 94;
        c.fill_circle(x, y, 26, color);
        c.circle(x, y, 26, c.theme_color(STD1));
    }
}

static bool theme_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type == PocketOSEventType::Tap && event.y < 180) {
        c.service_set_bool("THEME", "toggle", true);
        return true;
    }
    return false;
}
#endif

// ----------------------------------------------------------------------------
// HELLO
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_HELLO
constexpr uint16_t HELLO_ACCENT = 0xF81F;
static void hello_update(PocketOSAppContext& c) {
    c.gui_page("HELLO", "EXAMPLE");
    c.gui_panel(24, 110, c.width() - 48, 245, 32, true);
    c.center_text("HELLO", 160, 6, c.theme_color(STD1));
    c.center_text("WORLD", 235, 6, c.theme_color(ACC1));
    c.center_text("PocketOS application", 325, 2, c.theme_color(STD0));
}
#endif

// ----------------------------------------------------------------------------
// Target-selected application catalogue
// ----------------------------------------------------------------------------
static PocketOSApp APPS[] = {
#if POCKET_OS_APP_VIDEO
    {"VIDEO", "Video driver telemetry", IMG_GENERIC, video_init, video_update,
     nullptr, nullptr, VIDEO_Q, 2, nullptr, 0, VIDEO_ACCENT, true},
#endif
#if POCKET_OS_APP_TIME
    {"TIME", "Fullscreen time", IMG_CLOCK, nullptr, time_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, TIME_ACCENT, true},
#endif
#if POCKET_OS_APP_LEVEL
    {"LEVEL", "Orientation level", IMG_GENERIC, nullptr, level_update, nullptr,
     nullptr, LEVEL_Q, 1, nullptr, 0, LEVEL_ACCENT, true},
#endif
#if POCKET_OS_APP_POWER
    {"POWER", "Battery status", IMG_GENERIC, nullptr, power_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, POWER_ACCENT, true},
#endif
#if POCKET_OS_APP_AIR
    {"AIR", "Wireless scanner", IMG_GENERIC, nullptr, air_update, nullptr,
     air_event, AIR_Q, 1, nullptr, 0, AIR_ACCENT, true},
#endif
#if POCKET_OS_APP_PERF
    {"PERF", "Performance monitor", IMG_GENERIC, nullptr, perf_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, PERF_ACCENT, false},
#endif
#if POCKET_OS_APP_REGISTRY
    {"REGISTRY", "Registry inspector", IMG_GENERIC, nullptr, registry_update,
     nullptr, registry_event, nullptr, 0, nullptr, 0, REGISTRY_ACCENT, false},
#endif
#if POCKET_OS_APP_LOG
    {"LOG", "Logging monitor", IMG_GENERIC, nullptr, log_update, nullptr,
     log_event, nullptr, 0, nullptr, 0, LOG_ACCENT, false},
#endif
#if POCKET_OS_APP_APPMGR
    {"APPMGR", "Application manager", IMG_GENERIC, nullptr, apps_update,
     nullptr, apps_event, nullptr, 0, nullptr, 0, APPMGR_ACCENT, false},
#endif
#if POCKET_OS_APP_THEME
    {"THEME", "Theme", IMG_GENERIC, nullptr, theme_update, nullptr,
     theme_event, nullptr, 0, nullptr, 0, THEME_ACCENT, false},
#endif
#if POCKET_OS_APP_HELLO
    {"HELLO", "Hello World", IMG_GENERIC, nullptr, hello_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, HELLO_ACCENT, false},
#endif
};

} // namespace

PocketOSApp* pocket_os_default_apps(size_t& count) {
    count = sizeof(APPS) / sizeof(APPS[0]);
    return APPS;
}
