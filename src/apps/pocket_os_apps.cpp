#include "pocketos/gui.h"

#if defined(POCKET_OS_FREESTANDING)
#include "pocketos/freestanding_runtime.h"
#else
#include <math.h>
#include <stdio.h>
#include <string.h>
#endif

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

// ----------------------------------------------------------------------------
// LAUNCHER
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_LAUNCHER
constexpr uint16_t LAUNCHER_ACCENT = 0x259F;
constexpr int LAUNCHER_PAGE_SIZE = 6;
static int LAUNCHER_PAGE = 0;

static void launcher_init(PocketOSAppContext&) {
    LAUNCHER_PAGE = 0;
}

static const char* launcher_label(const char* id) {
    if (!id) return "?";
    if (strcmp(id, "REGISTRY") == 0) return "REG";
    if (strcmp(id, "APPMGR") == 0) return "APPS";
    return id;
}

static void launcher_update(PocketOSAppContext& c) {
    const int total = c.service_int("APPMGR", "count");
    const int app_count = total > 0 ? total - 1 : 0;
    const int page_count = app_count > 0
        ? (app_count + LAUNCHER_PAGE_SIZE - 1) / LAUNCHER_PAGE_SIZE : 1;
    if (LAUNCHER_PAGE >= page_count) LAUNCHER_PAGE = page_count - 1;
    char page[16];
    snprintf(page, sizeof(page), "%d / %d", LAUNCHER_PAGE + 1, page_count);
    c.gui_page("LAUNCHER", page);

    constexpr int CARD_WIDTH = 160;
    constexpr int CARD_HEIGHT = 104;
    for (int slot = 0; slot < LAUNCHER_PAGE_SIZE; ++slot) {
        const int item = 1 + LAUNCHER_PAGE * LAUNCHER_PAGE_SIZE + slot;
        if (item >= total) break;
        char key[24];
        snprintf(key, sizeof(key), "item%d_id", item);
        const char* id = c.service_string("APPMGR", key, "?");
        const int column = slot % 2;
        const int row = slot / 2;
        const int x = 18 + column * 172;
        const int y = 78 + row * 116;
        c.gui_panel(x, y, CARD_WIDTH, CARD_HEIGHT, 22, true);
        c.fill_circle(x + CARD_WIDTH / 2, y + 38, 29,
                      c.theme_color(ACC1));
        c.draw_image_scaled(pocket_os_app_icon(id),
                            x + CARD_WIDTH / 2 - 16, y + 22, 32, 32);
        const char* label = launcher_label(id);
        c.text(x + (CARD_WIDTH - c.text_width(
                   label, PocketOSTextSize::Small)) / 2,
               y + 76, PocketOSTextSize::Small,
               c.theme_color(STD1), label);
    }
}

static bool launcher_event(PocketOSAppContext& c,
                           const PocketOSEvent& event) {
    const int total = c.service_int("APPMGR", "count");
    const int app_count = total > 0 ? total - 1 : 0;
    const int page_count = app_count > 0
        ? (app_count + LAUNCHER_PAGE_SIZE - 1) / LAUNCHER_PAGE_SIZE : 1;
    if (event.type == PocketOSEventType::SwipeUp && page_count > 1) {
        LAUNCHER_PAGE = (LAUNCHER_PAGE + 1) % page_count;
        return true;
    }
    if (event.type != PocketOSEventType::Tap || event.y < 78) return false;
    const int column = event.x >= 184 ? 1 : 0;
    const int row = (event.y - 78) / 116;
    if (row < 0 || row >= 3) return false;
    const int item = 1 + LAUNCHER_PAGE * LAUNCHER_PAGE_SIZE +
                     row * 2 + column;
    if (item >= total) return false;
    char key[24];
    snprintf(key, sizeof(key), "item%d_id", item);
    return c.launch_app(c.service_string("APPMGR", key, ""));
}
#endif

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
    {"THEME", "LIGHT / DARK", pocket_os_icon(PocketOSIcon::Theme), nullptr,
     PocketOSQuickActionKind::Toggle, video_theme_value, video_theme_set,
     0.0f, 1.0f, 1.0f, ""},
    {"BRIGHT", "BRIGHTNESS", pocket_os_icon(PocketOSIcon::Video), nullptr,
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
    c.gui_metric(190, 78, 160, 112, "FRAME", frame_text, 1);
    constexpr const char* HISTORY_LABEL = "HISTORY";
    constexpr const char* MAX_LABEL = "40MS";
    pocketos::PocketGUIContainer captions(
        {18, 204, c.width() - 36,
         c.text_height(PocketOSTextSize::Small)});
    pocketos::PocketGUILabel history_label(
        {0, 0, c.text_width(HISTORY_LABEL, PocketOSTextSize::Small),
         c.text_height(PocketOSTextSize::Small)},
        HISTORY_LABEL, PocketOSTextSize::Small, c.theme_color(STD0));
    pocketos::PocketGUILabel max_label(
        {0, 0, c.text_width(MAX_LABEL, PocketOSTextSize::Small),
         c.text_height(PocketOSTextSize::Small)},
        MAX_LABEL, PocketOSTextSize::Small, c.theme_color(STD0),
        pocketos::PocketGUITextAlign::Right);
    captions.add_child(history_label, 0, 0,
                       pocketos::PocketGUIAlign::NorthWest);
    captions.add_child(max_label, 0, 0,
                       pocketos::PocketGUIAlign::NorthEast);
    captions.render(c);
    c.gui_sparkline(18, 238, c.width() - 36, 184,
                    graph, VIDEO_HISTORY_SIZE, VIDEO_ACCENT);
}
#endif

// ----------------------------------------------------------------------------
// TIME
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_TIME
constexpr uint16_t TIME_ACCENT = 0x07FF;

static void time_update(PocketOSAppContext& c) {
    c.clear(c.theme_color(BG0));

    const char* time = c.service_string("DATETIME", "hhmm", "--:--");
    const PocketOSTextSize size = c.text_width(time, PocketOSTextSize::Big) <=
        c.width() - 36 ? PocketOSTextSize::Big : PocketOSTextSize::Normal;
    c.center_text(time, (c.height() - c.text_height(size)) / 2,
                  size, c.theme_color(STD1));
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
    {"ZERO", "Zero current angle",
     pocket_os_icon(PocketOSIcon::Orientation), level_zero}
};

static void level_update(PocketOSAppContext& c) {
    c.gui_page("LEVEL", "IMU");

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
// GYROACCEL
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_GYROACCEL
constexpr uint16_t GYROACCEL_ACCENT = 0x1C9F;

static float clamp_unit(float value) {
    return fmaxf(0.0f, fminf(1.0f, value));
}

static void motion_bar(PocketOSAppContext& c, int x, const char* axis,
                       float value, float range) {
    constexpr int BAR_Y = 137;
    constexpr int BAR_WIDTH = 34;
    constexpr int BAR_HEIGHT = 224;
    const float normalized = clamp_unit((value / range + 1.0f) * 0.5f);
    const int knob_y = BAR_Y + static_cast<int>(
        (1.0f - normalized) * (BAR_HEIGHT - BAR_WIDTH));
    const int fill_y = knob_y + BAR_WIDTH / 2;

    c.text(x + (BAR_WIDTH - c.text_width(
               axis, PocketOSTextSize::Small)) / 2,
           105, PocketOSTextSize::Small, c.theme_color(STD1), axis);
    c.fill_rect(x, BAR_Y, BAR_WIDTH, BAR_HEIGHT, BAR_WIDTH / 2,
                c.theme_color(BG1));
    c.fill_rect(x, fill_y, BAR_WIDTH,
                BAR_Y + BAR_HEIGHT - fill_y, BAR_WIDTH / 2,
                GYROACCEL_ACCENT);
    c.fill_circle(x + BAR_WIDTH / 2, knob_y + BAR_WIDTH / 2,
                  BAR_WIDTH / 2 + 3, c.theme_color(BG0));
    c.fill_circle(x + BAR_WIDTH / 2, knob_y + BAR_WIDTH / 2,
                  BAR_WIDTH / 2 - 2, GYROACCEL_ACCENT);

    char raw[12];
    snprintf(raw, sizeof(raw), "%+.1f", value);
    c.text(x + (BAR_WIDTH - c.text_width(
               raw, PocketOSTextSize::Small)) / 2,
           372, PocketOSTextSize::Small, c.theme_color(STD0), raw);
}

static void gyroaccel_update(PocketOSAppContext& c) {
    c.gui_page("GYRO / ACCEL", "RAW IMU");
    const char* axes[] = {"X", "Y", "Z"};
    const int gyro_x[] = {18, 72, 126};
    const int accel_x[] = {210, 264, 318};
    const char* gyro_keys[] = {"gx", "gy", "gz"};
    const char* accel_keys[] = {"ax", "ay", "az"};

    c.text(61, 76, PocketOSTextSize::Small,
           c.theme_color(STD1), "GYRO");
    c.text(249, 76, PocketOSTextSize::Small,
           c.theme_color(STD1), "ACCEL");
    for (int axis = 0; axis < 3; ++axis) {
        motion_bar(c, gyro_x[axis], axes[axis],
                   c.service_float("ORIENT", gyro_keys[axis]), 256.0f);
        motion_bar(c, accel_x[axis], axes[axis],
                   c.service_float("ORIENT", accel_keys[axis]), 2.0f);
    }
    c.text(70, 414, PocketOSTextSize::Small,
           c.theme_color(STD0), "DEG/S");
    c.text(268, 414, PocketOSTextSize::Small,
           c.theme_color(STD0), "G");
}
#endif

// ----------------------------------------------------------------------------
// ORIENTATION
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_ORIENTATION
constexpr uint16_t ORIENTATION_ACCENT = 0x1C9F;

static float orientation_lock_value(PocketOSAppContext& c) {
    return c.service_bool("ORIENT", "locked") ? 1.0f : 0.0f;
}

static void orientation_lock_set(PocketOSAppContext& c, float value) {
    c.service_set_bool("ORIENT", "locked", value >= 0.5f);
    c.invalidate();
}

static PocketOSQuickAction ORIENTATION_Q[] = {
    {"LOCK", "LOCK ORIENTATION",
     pocket_os_icon(PocketOSIcon::Orientation), nullptr,
     PocketOSQuickActionKind::Toggle, orientation_lock_value,
     orientation_lock_set, 0.0f, 1.0f, 1.0f, ""}
};

static void orientation_update(PocketOSAppContext& c) {
    c.gui_page("ORIENTATION", "SERVICE");
    const bool landscape = c.service_bool("ORIENT", "landscape");
    const bool locked = c.service_bool("ORIENT", "locked");
    const char* mode = c.service_string("ORIENT", "mode", "PORTRAIT");

    c.center_text(mode, 88, PocketOSTextSize::Normal,
                  c.theme_color(STD1));

    // Device outline stays portrait while the blue plane shows the result.
    c.fill_rect(106, 150, 156, 238, 24, c.theme_color(STD0));
    c.fill_rect(115, 159, 138, 220, 18, c.theme_color(BG0));
    if (landscape) {
        c.fill_rect(48, 222, 272, 116, 18, ORIENTATION_ACCENT);
    } else {
        c.fill_rect(124, 158, 120, 222, 18, ORIENTATION_ACCENT);
    }

    const char* status = locked ? "LOCKED" : "AUTO";
    c.text((c.width() - c.text_width(
               status, PocketOSTextSize::Small)) / 2,
           408, PocketOSTextSize::Small,
           locked ? ORIENTATION_ACCENT : c.theme_color(STD0), status);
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
    c.gui_metric(18, 302, 160, 100, "VOLTS", voltage_text, 0);
    c.gui_metric(190, 302, 160, 100, "STATE",
                 charging ? "CHARGE" : "IDLE", charging ? 3 : 0);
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
    {"SCAN", "Scan WiFi", pocket_os_icon(PocketOSIcon::Network), air_scan}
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
                 "NETS", scanning ? "..." : count_text, 1);
    c.gui_metric(190, 82, 160, 100,
                 "SIGNAL", count ? rssi_text : "--", 0);
    c.gui_panel(18, 210, c.width() - 36, 108, 24, true);
    c.center_text(count ? ssid : "Tap to scan",
                  210 + (108 - c.text_height()) / 2,
                  PocketOSTextSize::Normal, c.theme_color(STD1));
    c.gui_button(70, 350, 228, 58,
                 scanning ? "SCANNING" : "SCAN", scanning, false);
}

static bool air_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap || event.y < 200) return false;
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

    char bytes_text[16];
    snprintf(bytes_text, sizeof(bytes_text), "%d", bytes);
    c.gui_metric(18, 78, 160, 98, "FPS", fps_text, 2);
    c.gui_metric(190, 78, 160, 98, "DRAW", draw_text, 0);
    c.gui_metric(18, 188, 160, 98, "BLIT", blit_text, 0);
    c.gui_metric(190, 188, 160, 98, "BYTES", bytes_text, 1);
    c.gui_sparkline(18, 298, c.width() - 36, 124, ordered, 24, 0);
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
    auto view = c.gui_list_begin(REG_LIST, "REGISTRY", "SYSTEM", count, 76);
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
    auto view = c.gui_list_begin(LOG_LIST, "LOG", "SERVICE", count, 76);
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
    auto view = c.gui_list_begin(APP_LIST, "APPS", "INSTALLED", count, 76);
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
    c.gui_page("THEME", "GUI");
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
// REPL
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_REPL
constexpr uint16_t REPL_ACCENT = 0x36D1;
static bool REPL_SHOW_HINT = true;

static void repl_help(PocketOSAppContext& c) {
    c.repl_execute("?");
    c.invalidate();
}

static void repl_clear(PocketOSAppContext& c) {
    c.repl_clear();
    c.repl_execute("version");
    c.invalidate();
}

static PocketOSQuickAction REPL_Q[] = {
    {"HELP", "Show command help", pocket_os_icon(PocketOSIcon::Serial), repl_help},
    {"CLEAR", "Clear output", pocket_os_icon(PocketOSIcon::Log), repl_clear}
};

static PocketOSSetting REPL_SETTINGS[] = {
    {"show_hint", "Show keyboard hint", PocketOSSettingType::Bool,
     &REPL_SHOW_HINT, 0.0f, 1.0f, 1.0f, ""}
};

static void repl_update(PocketOSAppContext& c) {
    c.gui_page("REPL", REPL_SHOW_HINT ? "TYPE IN REPL WINDOW" : "KERNEL");
    const int output_y = 78;
    const int output_height = 276;
    c.gui_panel(14, output_y, c.width() - 28, output_height, 18, false);

    const int line_height = c.text_height(PocketOSTextSize::Small) + 2;
    const int visible = (output_height - 20) / line_height;
    const int count = static_cast<int>(c.repl_output_count());
    const int first = count > visible ? count - visible : 0;
    int y = output_y + 10;
    for (int index = first; index < count; ++index) {
        c.text(24, y, PocketOSTextSize::Small, c.theme_color(STD1),
               c.repl_output_line(static_cast<size_t>(index)));
        y += line_height;
    }

    c.gui_panel(14, 370, c.width() - 28, 58, 18, true);
    c.text(24, 386, PocketOSTextSize::Small, c.theme_color(ACC1), ">");
    c.text(44, 386, PocketOSTextSize::Small, c.theme_color(STD1),
           c.repl_input());
}
#endif

// ----------------------------------------------------------------------------
// ANIMATION
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_ANIMATION
constexpr uint16_t ANIMATION_ACCENT = 0xFD20;
constexpr int ANIMATION_DURATION_MS = 900;
enum AnimationMode { AnimationDirect, AnimationSmooth, AnimationNone };
static int ANIMATION_MODE = AnimationDirect;
static float ANIMATION_PROGRESS = 0.0f;
static constexpr const char* ANIMATION_OPTIONS[] = {
    "DIRECT", "SMOOTH", "NONE"
};
static PocketOSSetting ANIMATION_SETTINGS[] = {
    {"mode", "Animation mode", PocketOSSettingType::Int, &ANIMATION_MODE,
     0.0f, 2.0f, 1.0f, ""}
};

static void animation_init(PocketOSAppContext& c) {
    ANIMATION_MODE = AnimationDirect;
    c.animate(ANIMATION_PROGRESS, 0.0f, 0);
}

static void animation_select(PocketOSAppContext& c, float value, void*) {
    ANIMATION_MODE = static_cast<int>(value);
    c.animate(ANIMATION_PROGRESS, 0.0f, 0);
    c.beep(760, 16);
}

static void animation_start(PocketOSAppContext& c, void*) {
    c.animate(ANIMATION_PROGRESS, 0.0f, 0);
    if (ANIMATION_MODE == AnimationNone) {
        c.animate(ANIMATION_PROGRESS, 1.0f, 0);
    } else {
        c.animate(ANIMATION_PROGRESS, 1.0f, ANIMATION_DURATION_MS);
    }
    c.beep(900, 20);
}

static float animation_visual_progress() {
    const float progress = ANIMATION_PROGRESS < 0.0f ? 0.0f
        : (ANIMATION_PROGRESS > 1.0f ? 1.0f : ANIMATION_PROGRESS);
    if (ANIMATION_MODE == AnimationSmooth) {
        return progress * progress * (3.0f - 2.0f * progress);
    }
    return progress;
}

static void animation_update(PocketOSAppContext& c) {
    c.gui_page("ANIMATION", ANIMATION_OPTIONS[ANIMATION_MODE]);
    c.gui_panel(18, 78, c.width() - 36, 144, 24, true);
    const int left = 32;
    const int right = c.width() - 32 - 64;
    const int image_x = left + static_cast<int>(
        (right - left) * animation_visual_progress());
    c.line(left, 184, right + 64, 184, c.theme_color(STD0));
    c.draw_image(pocket_os_crown_image(), image_x, 108);

    pocketos::PocketGUIChoice choice(
        {18, 246, c.width() - 36, 56}, ANIMATION_OPTIONS, 3,
        ANIMATION_MODE, animation_select);
    pocketos::PocketGUIButton start(
        {62, 330, c.width() - 124, 64}, "PLAY", animation_start);
    choice.render(c);
    start.render(c);
}

static bool animation_event(PocketOSAppContext& c,
                            const PocketOSEvent& event) {
    pocketos::PocketGUIChoice choice(
        {18, 246, c.width() - 36, 56}, ANIMATION_OPTIONS, 3,
        ANIMATION_MODE, animation_select);
    pocketos::PocketGUIButton start(
        {62, 330, c.width() - 124, 64}, "PLAY", animation_start);
    return start.event(c, event) || choice.event(c, event);
}
#endif

// ----------------------------------------------------------------------------
// HELLO
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_HELLO
constexpr uint16_t HELLO_ACCENT = 0xFBA0;
static float HELLO_BUTTON_PRESS = 0.0f;
static void hello_init(PocketOSAppContext&) {
    HELLO_BUTTON_PRESS = 0.0f;
}
static void hello_update(PocketOSAppContext& c) {
    constexpr int panel_y = 116;
    constexpr int panel_height = 238;
    c.clear(c.theme_color(BG0));
    c.draw_image(pocket_os_crown_image(), (c.width() - 64) / 2, 32);
    c.gui_panel(24, panel_y, c.width() - 48, panel_height, 28, true);
    c.center_text("Hello World!", panel_y + 44,
                  PocketOSTextSize::Normal, c.theme_color(STD1));
    c.gui_button(62, panel_y + 126, c.width() - 124, 64, "Press Me",
                 HELLO_BUTTON_PRESS > 0.2f, false);
}

static bool hello_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap || event.x < 62 ||
        event.x >= c.width() - 62 || event.y < 242 || event.y >= 306) {
        return false;
    }
    HELLO_BUTTON_PRESS = 1.0f;
    c.animate(HELLO_BUTTON_PRESS, 0.0f, 220);
    c.alert("HELLO", "Hello World!", 5000, HELLO_ACCENT);
    c.beep(940, 24);
    return true;
}
#endif

// ----------------------------------------------------------------------------
// Target-selected application catalogue
// ----------------------------------------------------------------------------
static PocketOSApp APPS[] = {
#if POCKET_OS_APP_LAUNCHER
    {"LAUNCHER", "Application launcher", pocket_os_app_icon("LAUNCHER"), launcher_init,
     launcher_update, nullptr, launcher_event, nullptr, 0, nullptr, 0,
     LAUNCHER_ACCENT, true},
#endif
#if POCKET_OS_APP_VIDEO
    {"VIDEO", "Video driver telemetry", pocket_os_app_icon("VIDEO"), video_init, video_update,
     nullptr, nullptr, VIDEO_Q, 2, nullptr, 0, VIDEO_ACCENT, true},
#endif
#if POCKET_OS_APP_TIME
    {"TIME", "Fullscreen time", pocket_os_app_icon("TIME"), nullptr, time_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, TIME_ACCENT, true},
#endif
#if POCKET_OS_APP_LEVEL
    {"LEVEL", "Orientation level", pocket_os_app_icon("LEVEL"), nullptr, level_update, nullptr,
     nullptr, LEVEL_Q, 1, nullptr, 0, LEVEL_ACCENT, true},
#endif
#if POCKET_OS_APP_GYROACCEL
    {"GYROACCEL", "Raw gyroscope and accelerometer", pocket_os_app_icon("GYROACCEL"),
     nullptr, gyroaccel_update, nullptr, nullptr, nullptr, 0, nullptr, 0,
     GYROACCEL_ACCENT, true},
#endif
#if POCKET_OS_APP_ORIENTATION
    {"ORIENTATION", "Portrait and landscape state", pocket_os_app_icon("ORIENTATION"),
     nullptr, orientation_update, nullptr, nullptr, ORIENTATION_Q, 1,
     nullptr, 0, ORIENTATION_ACCENT, true},
#endif
#if POCKET_OS_APP_POWER
    {"POWER", "Battery status", pocket_os_app_icon("POWER"), nullptr, power_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, POWER_ACCENT, true},
#endif
#if POCKET_OS_APP_AIR
    {"AIR", "Wireless scanner", pocket_os_app_icon("AIR"), nullptr, air_update, nullptr,
     air_event, AIR_Q, 1, nullptr, 0, AIR_ACCENT, true},
#endif
#if POCKET_OS_APP_PERF
    {"PERF", "Performance monitor", pocket_os_app_icon("PERF"), nullptr, perf_update, nullptr,
     nullptr, nullptr, 0, nullptr, 0, PERF_ACCENT, false},
#endif
#if POCKET_OS_APP_REGISTRY
    {"REGISTRY", "Registry inspector", pocket_os_app_icon("REGISTRY"), nullptr, registry_update,
     nullptr, registry_event, nullptr, 0, nullptr, 0, REGISTRY_ACCENT, false},
#endif
#if POCKET_OS_APP_LOG
    {"LOG", "Logging monitor", pocket_os_app_icon("LOG"), nullptr, log_update, nullptr,
     log_event, nullptr, 0, nullptr, 0, LOG_ACCENT, false},
#endif
#if POCKET_OS_APP_APPMGR
    {"APPMGR", "Application manager", pocket_os_app_icon("APPMGR"), nullptr, apps_update,
     nullptr, apps_event, nullptr, 0, nullptr, 0, APPMGR_ACCENT, false},
#endif
#if POCKET_OS_APP_THEME
    {"THEME", "Theme", pocket_os_app_icon("THEME"), nullptr, theme_update, nullptr,
     theme_event, nullptr, 0, nullptr, 0, THEME_ACCENT, false},
#endif
#if POCKET_OS_APP_ANIMATION
    {"ANIMATION", "Animation modes", pocket_os_app_icon("ANIMATION"), animation_init,
     animation_update, nullptr, animation_event, nullptr, 0,
     ANIMATION_SETTINGS, 1,
     ANIMATION_ACCENT, false},
#endif
#if POCKET_OS_APP_REPL
    {"REPL", "Kernel command interface", pocket_os_app_icon("REPL"), nullptr,
     repl_update, nullptr, nullptr, REPL_Q, 2, REPL_SETTINGS, 1,
     REPL_ACCENT, false},
#endif
#if POCKET_OS_APP_HELLO
    {"HELLO", "Hello World", pocket_os_app_icon("HELLO"), hello_init, hello_update, nullptr,
     hello_event, nullptr, 0, nullptr, 0, HELLO_ACCENT, false},
#endif
};

} // namespace

PocketOSApp* pocket_os_default_apps(size_t& count) {
    count = sizeof(APPS) / sizeof(APPS[0]);
    return APPS;
}
