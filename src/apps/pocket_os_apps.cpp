#include "pocketos/gui.h"
#include "pocketos/performance.h"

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

[[maybe_unused]] static float clamp_unit(float value) {
    return fmaxf(0.0f, fminf(1.0f, value));
}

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
    char page[32];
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
        c.draw_icon_chip(pocket_os_app_icon(id),
                         x + CARD_WIDTH / 2, y + 38, 29,
                         c.theme_color(ACC1), c.theme_color(BG0));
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
// CORE
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_CORE
constexpr uint16_t CORE_ACCENT = 0x36D1;

static void core_restart(PocketOSAppContext& c) {
    c.restart();
}

static float core_animations_value(PocketOSAppContext& c) {
    return c.animations_enabled() ? 1.0f : 0.0f;
}

static void core_animations_set(PocketOSAppContext& c, float value) {
    c.set_animations_enabled(value >= 0.5f);
}

static float core_fps_value(PocketOSAppContext& c) {
    return static_cast<float>(c.target_fps());
}

static void core_fps_set(PocketOSAppContext& c, float value) {
    c.set_target_fps(static_cast<int>(value));
}

static PocketOSQuickAction CORE_Q[] = {
    {"RESTART", "RESTART KERNEL", pocket_os_icon(PocketOSIcon::Restart),
     core_restart},
    {"ANIM", "ANIMATIONS", pocket_os_icon(PocketOSIcon::Animation), nullptr,
     PocketOSQuickActionKind::Toggle, core_animations_value,
     core_animations_set, 0.0f, 1.0f, 1.0f, ""},
    {"FPS", "TARGET FPS", pocket_os_icon(PocketOSIcon::Performance), nullptr,
     PocketOSQuickActionKind::Slider, core_fps_value, core_fps_set,
     10.0f, 60.0f, 5.0f, " FPS"}
};

static void core_update(PocketOSAppContext& c) {
    c.gui_page("CORE", "KERNEL");
    const int drivers = c.service_int("SYSINFO", "driver_count");
    const int services = c.service_int("SYSINFO", "service_count");
    const int apps = c.service_int("SYSINFO", "app_count");
    const float workload = c.service_float("SYSINFO", "workload_pct");
    const int state_bytes = c.service_int("SYSINFO", "state_bytes");
    const int state_capacity = c.service_int("SYSINFO", "state_capacity", 1);
    const int framebuffer = c.service_int("SYSINFO", "framebuffer_bytes");

    char driver_text[8], service_text[8], app_text[8];
    char workload_text[16], target_text[12], state_text[24], framebuffer_text[20];
    snprintf(driver_text, sizeof(driver_text), "%d", drivers);
    snprintf(service_text, sizeof(service_text), "%d", services);
    snprintf(app_text, sizeof(app_text), "%d", apps);
    snprintf(workload_text, sizeof(workload_text), "%.1f%%", workload);
    snprintf(target_text, sizeof(target_text), "%d", c.target_fps());
    snprintf(state_text, sizeof(state_text), "%d / %dK",
             state_bytes / 1024, state_capacity / 1024);
    snprintf(framebuffer_text, sizeof(framebuffer_text), "%dK",
             framebuffer / 1024);

    c.gui_metric(18, 78, 104, 88, "DRIVERS", driver_text, 1);
    c.gui_metric(132, 78, 104, 88, "SERVICES", service_text, 1);
    c.gui_metric(246, 78, 104, 88, "APPS", app_text, 1);
    c.gui_metric(18, 180, 160, 92, "WORKLOAD", workload_text, 2);
    c.gui_metric(190, 180, 160, 92, "TARGET FPS", target_text, 0);
    c.gui_progress(34, 292, c.width() - 68, workload / 100.0f,
                   CORE_ACCENT, true);
    c.gui_list_row(18, 330, c.width() - 36, "STATE", state_text, false);
    c.gui_list_row(18, 386, c.width() - 36,
                   "FRAMEBUFFER", framebuffer_text, false);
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
// INPUT
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_INPUT
constexpr uint16_t INPUT_ACCENT = 0xFD20;

static void input_update(PocketOSAppContext& c) {
    c.gui_page("INPUT", "DRIVER / SERVICE");
    const bool touching = c.service_bool("INPUT", "touching");
    const int touch_x = c.service_int("INPUT", "x");
    const int touch_y = c.service_int("INPUT", "y");
    const int display_w = c.service_int("VIDEO", "width", c.width());
    const int display_h = c.service_int("VIDEO", "height", c.height());
    const int button_count = c.service_int("INPUT", "button_count");
    const int total = c.service_int("INPUT", "total_presses");

    c.gui_panel(18, 82, 220, 244, 24, false);
    c.text(34, 96, PocketOSTextSize::Small,
           c.theme_color(STD0), "TOUCH SURFACE");
    const int px = 34 + clamp_unit(display_w > 0
        ? touch_x / static_cast<float>(display_w) : 0.0f) * 188;
    const int py = 126 + clamp_unit(display_h > 0
        ? touch_y / static_cast<float>(display_h) : 0.0f) * 180;
    c.fill_circle(px, py, touching ? 18 : 8,
                  touching ? INPUT_ACCENT : c.theme_color(STD0));

    char buttons[12], presses[12], coordinates[24];
    snprintf(buttons, sizeof(buttons), "%d", button_count);
    snprintf(presses, sizeof(presses), "%d", total);
    snprintf(coordinates, sizeof(coordinates), "%d, %d", touch_x, touch_y);
    c.gui_metric(250, 82, 100, 112, "BUTTONS", buttons, 1);
    c.gui_metric(250, 208, 100, 118, "PRESSES", presses, 1);
    c.gui_list_row(18, 348, c.width() - 36, "POSITION", coordinates, false);
    c.gui_status_chip(18, 408, touching ? "TOUCH" : "IDLE", touching);
}
#endif

// ----------------------------------------------------------------------------
// AUDIO
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_AUDIO
constexpr uint16_t AUDIO_ACCENT = 0x55BF;

static float audio_mute_value(PocketOSAppContext& c) {
    return c.service_bool("AUDIO", "muted") ? 1.0f : 0.0f;
}

static void audio_mute_set(PocketOSAppContext& c, float value) {
    c.service_set_bool("AUDIO", "muted", value >= 0.5f);
}

static float audio_volume_value(PocketOSAppContext& c) {
    return static_cast<float>(c.service_int("AUDIO", "volume", 70));
}

static void audio_volume_set(PocketOSAppContext& c, float value) {
    c.service_set_int("AUDIO", "volume", static_cast<int>(value));
}

static void audio_test(PocketOSAppContext& c) {
    c.beep(880, 120);
}

static PocketOSQuickAction AUDIO_Q[] = {
    {"MUTE", "MUTE AUDIO", pocket_os_icon(PocketOSIcon::Audio), nullptr,
     PocketOSQuickActionKind::Toggle, audio_mute_value, audio_mute_set,
     0.0f, 1.0f, 1.0f, ""},
    {"VOLUME", "VOLUME", pocket_os_icon(PocketOSIcon::Audio), nullptr,
     PocketOSQuickActionKind::Slider, audio_volume_value, audio_volume_set,
     0.0f, 100.0f, 5.0f, "%"},
    {"TEST", "TEST TONE", pocket_os_icon(PocketOSIcon::Audio), audio_test}
};

static void audio_update(PocketOSAppContext& c) {
    c.gui_page("AUDIO", "DRIVER / SERVICE");
    const int volume = c.service_int("AUDIO", "volume", 70);
    const float microphone = clamp_unit(c.service_float("AUDIO", "mic_level"));
    const bool muted = c.service_bool("AUDIO", "muted");
    char volume_text[12], mic_text[12];
    snprintf(volume_text, sizeof(volume_text), "%d%%", volume);
    snprintf(mic_text, sizeof(mic_text), "%d%%",
             static_cast<int>(microphone * 100.0f));

    c.gui_metric(18, 82, 160, 110, "VOLUME", volume_text, muted ? 0 : 2);
    c.gui_metric(190, 82, 160, 110, "MIC", mic_text, 1);
    c.gui_panel(18, 214, c.width() - 36, 140, 26, false);
    c.gui_gauge(c.width() / 2, 284, 52, microphone, AUDIO_ACCENT);
    c.gui_progress(42, 378, c.width() - 84, volume / 100.0f,
                   AUDIO_ACCENT, true);
    c.gui_status_chip(18, 410, muted ? "MUTED" : "ACTIVE", !muted);
}
#endif

// ----------------------------------------------------------------------------
// STORAGE
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_STORAGE
constexpr uint16_t STORAGE_ACCENT = 0x07FF;

static void storage_update(PocketOSAppContext& c) {
    c.gui_page("STORAGE", "DRIVER / SERVICE");
    const bool ready = c.service_bool("STORAGE", "ready");
    const int megabytes = c.service_int("STORAGE", "mb");
    char value[20];
    snprintf(value, sizeof(value), "%d MB", megabytes);

    c.gui_panel(30, 96, c.width() - 60, 242, 30, true);
    c.fill_rect(84, 140, 200, 142, 20,
                ready ? STORAGE_ACCENT : c.theme_color(STD0));
    c.fill_rect(112, 122, 88, 30, 8,
                ready ? STORAGE_ACCENT : c.theme_color(STD0));
    c.center_text(ready ? value : "NO MEDIA", 195,
                  PocketOSTextSize::Normal, c.rgb565(255, 255, 255));
    c.gui_status_chip(30, 354, ready ? "MOUNTED" : "UNAVAILABLE", ready);
    c.gui_list_row(30, 384, c.width() - 60,
                   "CAPACITY", ready ? value : "--", false);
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
    const char* detail = c.service_string("ORIENT", "detail", "PORTRAIT UP");
    const int rotation = c.service_int("ORIENT", "rotation", 0);

    c.center_text(mode, 72, PocketOSTextSize::Normal,
                  c.theme_color(STD1));
    c.center_text(detail, 116, PocketOSTextSize::Small,
                  c.theme_color(STD0));

    c.gui_panel(22, 146, c.width() - 44, 214, 28, true);
    c.fill_rect(38, 164, c.width() - 76, 178, 24,
                c.theme_color(BG0));

    if (landscape) {
        c.fill_rect(56, 216, c.width() - 112, 74, 20,
                    ORIENTATION_ACCENT);
        c.rect(86, 196, c.width() - 172, 114, c.theme_color(STD0));
        c.line(86, 253, c.width() - 86, 253, c.theme_color(STD0));
    } else {
        c.fill_rect(132, 174, 104, 158, 20, ORIENTATION_ACCENT);
        c.rect(118, 164, 132, 178, c.theme_color(STD0));
        c.line(118, 196, 250, 196, c.theme_color(STD0));
    }

    char rotation_text[12];
    snprintf(rotation_text, sizeof(rotation_text), "%d DEG", rotation);
    c.center_text(rotation_text, 378, PocketOSTextSize::Small,
                  ORIENTATION_ACCENT);

    const char* status = locked ? "LOCKED" : "AUTO";
    c.text((c.width() - c.text_width(
               status, PocketOSTextSize::Small)) / 2,
           412, PocketOSTextSize::Small,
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
static PocketOSPerformanceSuite PERF_SUITE;
static PocketOSListViewState PERF_LIST;
static bool PERF_REPORTED = false;

static uint32_t perf_clock(void* user) {
    return static_cast<PocketOSAppContext*>(user)->micros();
}

static void perf_print(PocketOSAppContext& c) {
    c.repl_write("PocketOS performance results:");
    const char* category = nullptr;
    for (size_t index = 0; index < PERF_SUITE.result_count(); ++index) {
        const PocketOSPerformanceResult* result = PERF_SUITE.result(index);
        if (!result) continue;
        if (!category || strcmp(category, result->category) != 0) {
            category = result->category;
            char heading[32];
            snprintf(heading, sizeof(heading), "%s:", category);
            c.repl_write(heading);
        }
        char line[80];
        pocket_os_performance_format(*result, line, sizeof(line));
        c.repl_write(line);
    }
    char summary[40];
    snprintf(summary, sizeof(summary), "Benchmarks: %u / %u",
             static_cast<unsigned>(PERF_SUITE.result_count()),
             static_cast<unsigned>(PERF_SUITE.total_count()));
    c.repl_write(summary);
    PERF_REPORTED = true;
}

static void perf_reset(PocketOSAppContext& c) {
    PERF_SUITE.reset();
    PERF_LIST = {};
    PERF_REPORTED = false;
    c.invalidate();
}

static void perf_print_action(PocketOSAppContext& c) {
    perf_print(c);
}

static PocketOSQuickAction PERF_Q[] = {
    {"RUN", "RUN BENCHMARKS", pocket_os_icon(PocketOSIcon::Performance),
     perf_reset},
    {"PRINT", "PRINT RESULTS", pocket_os_icon(PocketOSIcon::Log),
     perf_print_action}
};

static void perf_init(PocketOSAppContext& c) {
    perf_reset(c);
}

static void perf_update(PocketOSAppContext& c) {
    if (!PERF_SUITE.finished()) {
        PERF_SUITE.run_next(perf_clock, &c);
        c.invalidate();
    }
    if (PERF_SUITE.finished() && !PERF_REPORTED) perf_print(c);

    char status[24];
    snprintf(status, sizeof(status), PERF_SUITE.finished()
             ? "COMPLETE %u / %u" : "RUNNING %u / %u",
             static_cast<unsigned>(PERF_SUITE.result_count()),
             static_cast<unsigned>(PERF_SUITE.total_count()));
    const int count = static_cast<int>(PERF_SUITE.result_count());
    auto view = c.gui_list_begin(PERF_LIST, "PERF", status, count, 70);
    for (int index = view.first; index <= view.last; ++index) {
        const PocketOSPerformanceResult* result = PERF_SUITE.result(
            static_cast<size_t>(index));
        if (!result) continue;
        char rate[24];
        snprintf(rate, sizeof(rate), "%.0f /s", result->per_second);
        c.gui_list_item(view, index, result->name, result->category, rate,
                        false);
    }
    c.gui_list_end(view, PERF_LIST);
}

static bool perf_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    return c.gui_list_event(PERF_LIST, event,
                            static_cast<int>(PERF_SUITE.result_count()));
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
// FOUNTAIN
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_FOUNTAIN
#if defined(ARDUINO_ARCH_ESP32)
constexpr int FOUNTAIN_PARTICLE_COUNT = 20;
#else
constexpr int FOUNTAIN_PARTICLE_COUNT = 28;
#endif
constexpr float FOUNTAIN_GRAVITY = 0.14f;
constexpr float FOUNTAIN_MIN_LAUNCH_VY = 8.6f;
constexpr float FOUNTAIN_MAX_LAUNCH_VY = 12.0f;
constexpr int FOUNTAIN_FLOOR_Y_OFFSET = 60;
constexpr int FOUNTAIN_AREA_TOP = 78;

struct FountainParticle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    int radius = 14;
    int icon_size = 18;
    int icon_index = 0;
    uint16_t circle = 0;
    uint16_t icon = 0;
};

static FountainParticle FOUNTAIN_PARTICLES[FOUNTAIN_PARTICLE_COUNT] = {};
static uint32_t FOUNTAIN_LAST_MS = 0;
static uint32_t FOUNTAIN_TICK = 0;

static const PocketOSIcon FOUNTAIN_ICONS[] = {
    PocketOSIcon::Video, PocketOSIcon::Audio, PocketOSIcon::Input,
    PocketOSIcon::Sensors, PocketOSIcon::Storage, PocketOSIcon::Network,
    PocketOSIcon::DateTime, PocketOSIcon::Orientation, PocketOSIcon::Power,
    PocketOSIcon::Performance, PocketOSIcon::Registry, PocketOSIcon::Theme,
    PocketOSIcon::Animation, PocketOSIcon::Hello
};

static uint32_t fountain_hash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

static void fountain_reset_particle(PocketOSAppContext& c, int index,
                                    uint32_t tick, bool staggered) {
    FountainParticle& particle = FOUNTAIN_PARTICLES[index];
    const uint32_t seed = fountain_hash(
        tick * 131u + static_cast<uint32_t>(index * 17 + 3));
    particle.x = c.width() * 0.5f +
        static_cast<float>(static_cast<int>(seed % 121u) - 60);
    particle.y = static_cast<float>(
        c.height() + (staggered ? static_cast<int>((seed >> 8) % 140u) : 0));
    particle.vx = static_cast<float>(
        static_cast<int>((seed >> 9) % 81u) - 40) * 0.20f;
    particle.vy = -FOUNTAIN_MIN_LAUNCH_VY -
        static_cast<float>((seed >> 18) % 58u) *
        ((FOUNTAIN_MAX_LAUNCH_VY - FOUNTAIN_MIN_LAUNCH_VY) / 58.0f);
#if defined(ARDUINO_ARCH_ESP32)
    particle.radius = 11 + static_cast<int>((seed >> 23) % 7u);
    particle.icon_size = particle.radius + 5;
#else
    particle.radius = 13 + static_cast<int>((seed >> 23) % 9u);
    particle.icon_size = particle.radius + 7;
#endif
    particle.icon_index = static_cast<int>(
        seed % (sizeof(FOUNTAIN_ICONS) / sizeof(FOUNTAIN_ICONS[0])));
    particle.circle = c.rgb565(
        static_cast<uint8_t>(70 + (seed & 0x7Fu)),
        static_cast<uint8_t>(70 + ((seed >> 7) & 0x7Fu)),
        static_cast<uint8_t>(70 + ((seed >> 14) & 0x7Fu)));
    particle.icon = ((seed >> 22) & 1u)
        ? c.theme_color(BG0)
        : c.rgb565(255, 255, 255);
}

static void fountain_init(PocketOSAppContext& c) {
    FOUNTAIN_LAST_MS = c.millis();
    FOUNTAIN_TICK = 1;
    for (int i = 0; i < FOUNTAIN_PARTICLE_COUNT; ++i) {
        fountain_reset_particle(c, i, FOUNTAIN_TICK + static_cast<uint32_t>(i),
                                true);
    }
}

static void fountain_update(PocketOSAppContext& c) {
    c.gui_page("FOUNTAIN", "ICONS");
    const uint32_t now = c.millis();
    float dt = static_cast<float>(now - FOUNTAIN_LAST_MS) / 16.0f;
    if (dt < 0.25f) dt = 0.25f;
    if (dt > 2.5f) dt = 2.5f;
    FOUNTAIN_LAST_MS = now;
    ++FOUNTAIN_TICK;

    c.fill_rect(18, FOUNTAIN_AREA_TOP, c.width() - 36, c.height() - 118, 0,
                c.theme_color(BG1));
    c.line(30, c.height() - FOUNTAIN_FLOOR_Y_OFFSET,
           c.width() - 30, c.height() - FOUNTAIN_FLOOR_Y_OFFSET,
           c.theme_color(STD0));

    for (int i = 0; i < FOUNTAIN_PARTICLE_COUNT; ++i) {
        FountainParticle& particle = FOUNTAIN_PARTICLES[i];
        particle.x += particle.vx * dt;
        particle.y += particle.vy * dt;
        particle.vy += FOUNTAIN_GRAVITY * dt;
        if (particle.y < -44.0f || particle.x < -44.0f ||
            particle.x > c.width() + 44.0f || particle.y > c.height() + 12.0f) {
            fountain_reset_particle(c, i,
                                    FOUNTAIN_TICK + static_cast<uint32_t>(i),
                                    false);
        }
        c.draw_icon_chip(
            pocket_os_icon(FOUNTAIN_ICONS[particle.icon_index]),
            static_cast<int>(particle.x), static_cast<int>(particle.y),
            particle.radius, particle.circle, particle.icon, particle.icon_size);
    }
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
#if POCKET_OS_HAS_APPS
static PocketOSApp APPS[] = {
#if POCKET_OS_APP_LAUNCHER
    {"LAUNCHER", "Application launcher", pocket_os_app_icon("LAUNCHER"), launcher_init,
     launcher_update, nullptr, launcher_event, nullptr, 0, nullptr, 0,
     LAUNCHER_ACCENT, true},
#endif
#if POCKET_OS_APP_CORE
    {"CORE", "Kernel monitor and controls", pocket_os_app_icon("CORE"), nullptr,
     core_update, nullptr, nullptr, CORE_Q, 3, nullptr, 0, CORE_ACCENT, true},
#endif
#if POCKET_OS_APP_VIDEO
    {"VIDEO", "Video driver telemetry", pocket_os_app_icon("VIDEO"), video_init, video_update,
     nullptr, nullptr, VIDEO_Q, 2, nullptr, 0, VIDEO_ACCENT, true},
#endif
#if POCKET_OS_APP_INPUT
    {"INPUT", "Touch and button monitor", pocket_os_app_icon("INPUT"), nullptr,
     input_update, nullptr, nullptr, nullptr, 0, nullptr, 0,
     INPUT_ACCENT, true},
#endif
#if POCKET_OS_APP_AUDIO
    {"AUDIO", "Audio input and output", pocket_os_app_icon("AUDIO"), nullptr,
     audio_update, nullptr, nullptr, AUDIO_Q, 3, nullptr, 0,
     AUDIO_ACCENT, true},
#endif
#if POCKET_OS_APP_STORAGE
    {"STORAGE", "Storage state", pocket_os_app_icon("STORAGE"), nullptr,
     storage_update, nullptr, nullptr, nullptr, 0, nullptr, 0,
     STORAGE_ACCENT, true},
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
    {"PERF", "On-target benchmark suite", pocket_os_app_icon("PERF"), perf_init,
     perf_update, nullptr, perf_event, PERF_Q, 2, nullptr, 0,
     PERF_ACCENT, false},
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
#if POCKET_OS_APP_FOUNTAIN
    {"FOUNTAIN", "Icon fountain performance demo", pocket_os_app_icon("FOUNTAIN"),
     fountain_init, fountain_update, nullptr, nullptr, nullptr, 0,
     nullptr, 0, 0x3DD7, false},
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
#endif

} // namespace

#if POCKET_OS_HAS_APPS
PocketOSApp* pocket_os_default_apps(size_t& count) {
    count = sizeof(APPS) / sizeof(APPS[0]);
    return APPS;
}
#else
PocketOSApp* pocket_os_default_apps(size_t& count) {
    count = 0;
    return nullptr;
}
#endif
