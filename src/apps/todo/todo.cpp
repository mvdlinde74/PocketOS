// TODO is a deliberately small GTD application for PocketOS.
// Capture first. Decide later. Keep Today clean.

#if POCKET_OS_APP_TODO

#include "settings.h"

constexpr uint16_t TODO_ACCENT = 0x35DF;
constexpr uint32_t TODO_MAGIC = 0x31445447u;  // "GTD1"
constexpr uint16_t TODO_VERSION = 1;
constexpr int TODO_MAX_ITEMS = 48;
constexpr int TODO_TEXT_BYTES = 64;
constexpr int TODO_WHO_BYTES = 28;
constexpr uint32_t TODO_DAY_MS = 86400000u;
constexpr const char* TODO_FILE = "apps/todo.dat";

enum class TodoBucket : uint8_t {
    Inbox,
    Today,
    Delegated,
    Memory,
    Finished,
};

enum class TodoView : uint8_t {
    Tabs,
    ProcessActionable,
    ProcessRemember,
    ProcessByMe,
    DelegateWho,
    DelegateDays,
    Keyboard,
};

enum class TodoInput : uint8_t {
    None,
    Capture,
    WaitingFor,
};

struct TodoItem {
    uint8_t used = 0;
    TodoBucket bucket = TodoBucket::Inbox;
    uint16_t reminder_days = 0;
    uint32_t reminder_started_ms = 0;
    char text[TODO_TEXT_BYTES] = {};
    char waiting_for[TODO_WHO_BYTES] = {};
};

struct TodoDatabase {
    uint32_t magic = TODO_MAGIC;
    uint16_t version = TODO_VERSION;
    uint16_t reserved = 0;
    TodoItem items[TODO_MAX_ITEMS] = {};
    uint32_t checksum = 0;
};

static TodoDatabase TODO_DB;
static TodoView TODO_VIEW = TodoView::Tabs;
static TodoInput TODO_INPUT = TodoInput::None;
static TodoBucket TODO_TAB = TodoBucket::Inbox;
static int TODO_SCROLL[5] = {};
static int TODO_PROCESS_INDEX = -1;
static int TODO_REMINDER_DAYS = 3;
static char TODO_EDIT[TODO_TEXT_BYTES] = {};
static int TODO_EDIT_LEN = 0;
static bool TODO_SHIFT = true;
static bool TODO_NUMBERS = false;
static bool TODO_STORAGE_OK = true;
static bool TODO_DUE_ALERTED[TODO_MAX_ITEMS] = {};

// Keep large database initialization out of the ESP32 loop-task stack.
static void todo_zero_storage(void* destination, size_t bytes) {
    memset(destination, 0, bytes);
}

static uint32_t todo_checksum(const TodoDatabase& db) {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&db);
    const size_t length = sizeof(TodoDatabase) - sizeof(db.checksum);
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static void todo_reset_database() {
    // TodoDatabase is roughly 4.8 KiB. Aggregate assignment may materialize a
    // second full database on the small Arduino loop-task stack.
    todo_zero_storage(&TODO_DB, sizeof(TODO_DB));
    TODO_DB.magic = TODO_MAGIC;
    TODO_DB.version = TODO_VERSION;
}

static bool todo_save(PocketOSAppContext& c) {
    TODO_DB.checksum = todo_checksum(TODO_DB);
    TODO_STORAGE_OK = c.write_file(TODO_FILE, &TODO_DB, sizeof(TODO_DB));
    return TODO_STORAGE_OK;
}

static void todo_load(PocketOSAppContext& c) {
    size_t size = 0;
    // Read directly into static storage instead of putting a full database on
    // the loop-task stack. Invalid or absent data is replaced below.
    todo_zero_storage(&TODO_DB, sizeof(TODO_DB));
    if (c.read_file(TODO_FILE, &TODO_DB, sizeof(TODO_DB), size) &&
        size == sizeof(TODO_DB) && TODO_DB.magic == TODO_MAGIC &&
        TODO_DB.version == TODO_VERSION &&
        TODO_DB.checksum == todo_checksum(TODO_DB)) {
        TODO_STORAGE_OK = true;
        return;
    }
    todo_reset_database();
    TODO_STORAGE_OK = todo_save(c);
}

static int todo_bucket_index(TodoBucket bucket) {
    return static_cast<int>(bucket);
}

static int todo_count(TodoBucket bucket) {
    int count = 0;
    for (int i = 0; i < TODO_MAX_ITEMS; ++i) {
        if (TODO_DB.items[i].used && TODO_DB.items[i].bucket == bucket) ++count;
    }
    return count;
}

static int todo_nth(TodoBucket bucket, int nth) {
    int seen = 0;
    for (int i = 0; i < TODO_MAX_ITEMS; ++i) {
        if (!TODO_DB.items[i].used || TODO_DB.items[i].bucket != bucket) continue;
        if (seen == nth) return i;
        ++seen;
    }
    return -1;
}

static int todo_allocate() {
    for (int i = 0; i < TODO_MAX_ITEMS; ++i) {
        if (!TODO_DB.items[i].used) {
            TODO_DB.items[i] = {};
            TODO_DB.items[i].used = 1;
            return i;
        }
    }
    return -1;
}

static void todo_copy(char* destination, size_t capacity, const char* source) {
    if (!destination || capacity == 0) return;
    size_t n = 0;
    while (source && source[n] && n + 1 < capacity) {
        destination[n] = source[n];
        ++n;
    }
    destination[n] = 0;
}

static void todo_remove(int index) {
    if (index < 0 || index >= TODO_MAX_ITEMS) return;
    TODO_DB.items[index] = {};
}

static void todo_move(int index, TodoBucket bucket) {
    if (index < 0 || index >= TODO_MAX_ITEMS || !TODO_DB.items[index].used) return;
    TODO_DB.items[index].bucket = bucket;
}

static bool todo_reminder_due(const PocketOSAppContext& c, const TodoItem& item) {
    if (!item.used || item.bucket != TodoBucket::Delegated || item.reminder_days == 0)
        return false;
    const uint32_t now = c.millis();
    if (now < item.reminder_started_ms) return false; // reboot-safe: never fire early
    const uint32_t elapsed = now - item.reminder_started_ms;
    return elapsed >= static_cast<uint32_t>(item.reminder_days) * TODO_DAY_MS;
}

static int todo_days_remaining(const PocketOSAppContext& c, const TodoItem& item) {
    if (item.reminder_days == 0) return 0;
    const uint32_t now = c.millis();
    if (now < item.reminder_started_ms) return item.reminder_days;
    const uint32_t elapsed = now - item.reminder_started_ms;
    const uint32_t total = static_cast<uint32_t>(item.reminder_days) * TODO_DAY_MS;
    if (elapsed >= total) return 0;
    const uint32_t remaining = total - elapsed;
    return static_cast<int>((remaining + TODO_DAY_MS - 1u) / TODO_DAY_MS);
}

static void todo_begin_input(TodoInput input, const char* initial = "") {
    TODO_INPUT = input;
    TODO_VIEW = TodoView::Keyboard;
    todo_copy(TODO_EDIT, sizeof(TODO_EDIT), initial);
    TODO_EDIT_LEN = static_cast<int>(strlen(TODO_EDIT));
    TODO_SHIFT = TODO_EDIT_LEN == 0;
    TODO_NUMBERS = false;
}

static void todo_append_char(char value) {
    if (TODO_EDIT_LEN < 0) TODO_EDIT_LEN = 0;
    if (TODO_EDIT_LEN + 1 >= static_cast<int>(sizeof(TODO_EDIT))) return;
    TODO_EDIT[TODO_EDIT_LEN++] = value;
    TODO_EDIT[TODO_EDIT_LEN] = 0;
    if (value != ' ') TODO_SHIFT = false;
}

static void todo_backspace() {
    if (TODO_EDIT_LEN <= 0) return;
    TODO_EDIT[--TODO_EDIT_LEN] = 0;
}

static const char* todo_tab_name(TodoBucket bucket, bool compact) {
    switch (bucket) {
        case TodoBucket::Inbox: return "INBOX";
        case TodoBucket::Today: return "TODAY";
        case TodoBucket::Delegated: return compact ? "WAIT" : "DELEGATED";
        case TodoBucket::Memory: return compact ? "MEM" : "MEMORIES";
        case TodoBucket::Finished: return compact ? "DONE" : "FINISHED";
    }
    return "";
}

static void todo_draw_center(PocketOSAppContext& c, int x, int y, int w,
                             const char* text, PocketOSTextSize size,
                             uint16_t color) {
    c.text(x + (w - c.text_width(text, size)) / 2, y, size, color, text);
}

static void todo_draw_tabs(PocketOSAppContext& c) {
    const int y = 67;
    const int h = 38;
    const int gap = 3;
    const int margin = 8;
    const int w = (c.width() - margin * 2 - gap * 4) / 5;
    const bool compact = c.width() < 360;
    for (int i = 0; i < 5; ++i) {
        const int x = margin + i * (w + gap);
        const bool selected = i == todo_bucket_index(TODO_TAB);
        c.fill_rect(x, y, w, h, 10,
                    selected ? TODO_ACCENT : c.theme_color(PocketOSThemeColor::Surface));
        const char* label = todo_tab_name(static_cast<TodoBucket>(i), compact);
        todo_draw_center(c, x, y + 12, w, label, PocketOSTextSize::Small,
                         selected ? c.rgb565(255, 255, 255)
                                  : c.theme_color(PocketOSThemeColor::TextMuted));
    }
}

static void todo_draw_empty_inbox(PocketOSAppContext& c) {
    c.gui_panel(34, 135, c.width() - 68, 188, 30, true);
    c.center_text("0", 162, PocketOSTextSize::Big, TODO_ACCENT);
    c.center_text("INBOX ZERO", 229, PocketOSTextSize::Normal,
                  c.theme_color(PocketOSThemeColor::Text));
    c.center_text("HAPPY PLACE", 263, PocketOSTextSize::Small,
                  c.theme_color(PocketOSThemeColor::TextMuted));
}

static void todo_draw_empty(PocketOSAppContext& c, const char* title,
                            const char* subtitle) {
    c.gui_panel(34, 145, c.width() - 68, 140, 28, true);
    c.center_text(title, 184, PocketOSTextSize::Normal,
                  c.theme_color(PocketOSThemeColor::Text));
    c.center_text(subtitle, 224, PocketOSTextSize::Small,
                  c.theme_color(PocketOSThemeColor::TextMuted));
}

static void todo_draw_row(PocketOSAppContext& c, int y, int index,
                          TodoBucket bucket) {
    const TodoItem& item = TODO_DB.items[index];
    const int x = 16;
    const int w = c.width() - 32;
    c.fill_rect(x, y, w, 48, 14, c.theme_color(PocketOSThemeColor::Surface));

    char prefix[6] = "";
    if (bucket == TodoBucket::Today) todo_copy(prefix, sizeof(prefix), "[ ]");
    else if (bucket == TodoBucket::Finished) todo_copy(prefix, sizeof(prefix), "[x]");
    else if (bucket == TodoBucket::Delegated) todo_copy(prefix, sizeof(prefix), "->");
    else if (bucket == TodoBucket::Memory) todo_copy(prefix, sizeof(prefix), "*");
    else todo_copy(prefix, sizeof(prefix), ">");

    c.text(x + 10, y + 15, PocketOSTextSize::Small,
           bucket == TodoBucket::Finished ? c.theme_color(PocketOSThemeColor::TextMuted)
                                          : TODO_ACCENT,
           prefix);

    char line[47] = {};
    todo_copy(line, sizeof(line), item.text);
    c.text(x + 38, y + 8, PocketOSTextSize::Small,
           c.theme_color(PocketOSThemeColor::Text), line);

    if (bucket == TodoBucket::Delegated) {
        char detail[48];
        if (todo_reminder_due(c, item)) {
            snprintf(detail, sizeof(detail), "%s  /  DUE",
                     item.waiting_for[0] ? item.waiting_for : "waiting");
        } else {
            snprintf(detail, sizeof(detail), "%s  /  %dd",
                     item.waiting_for[0] ? item.waiting_for : "waiting",
                     todo_days_remaining(c, item));
        }
        c.text(x + 38, y + 27, PocketOSTextSize::Small,
               c.theme_color(PocketOSThemeColor::TextMuted), detail);
    }
}

static void todo_draw_list(PocketOSAppContext& c) {
    const int count = todo_count(TODO_TAB);
    if (count == 0) {
        if (TODO_TAB == TodoBucket::Inbox) todo_draw_empty_inbox(c);
        else if (TODO_TAB == TodoBucket::Today) todo_draw_empty(c, "CLEAR DAY", "NO OPEN ACTIONS");
        else if (TODO_TAB == TodoBucket::Delegated) todo_draw_empty(c, "NOT WAITING", "NOTHING DELEGATED");
        else if (TODO_TAB == TodoBucket::Memory) todo_draw_empty(c, "EMPTY MEMORY", "NOTHING PARKED");
        else todo_draw_empty(c, "NO HISTORY", "FINISHED ITEMS LAND HERE");
        return;
    }

    const int row_y = 116;
    const int row_h = 54;
    const int available = c.height() - row_y - 58;
    int visible = available / row_h;
    if (visible < 1) visible = 1;
    int& scroll = TODO_SCROLL[todo_bucket_index(TODO_TAB)];
    if (scroll < 0) scroll = 0;
    const int max_scroll = count > visible ? count - visible : 0;
    if (scroll > max_scroll) scroll = max_scroll;

    for (int row = 0; row < visible && scroll + row < count; ++row) {
        const int index = todo_nth(TODO_TAB, scroll + row);
        if (index >= 0) todo_draw_row(c, row_y + row * row_h, index, TODO_TAB);
    }

    if (count > visible) {
        char page[40];
        snprintf(page, sizeof(page), "%d-%d / %d", scroll + 1,
                 scroll + visible < count ? scroll + visible : count, count);
        c.text(18, c.height() - 39, PocketOSTextSize::Small,
               c.theme_color(PocketOSThemeColor::TextMuted), page);
    }
}

static void todo_draw_capture_button(PocketOSAppContext& c) {
    if (TODO_TAB != TodoBucket::Inbox) return;
    const int y = c.height() - 55;
    c.gui_button(c.width() - 132, y, 116, 42, "+ INBOX", false, true);
}

static void todo_draw_tabs_view(PocketOSAppContext& c) {
    char subtitle[48];
    if (!TODO_STORAGE_OK) todo_copy(subtitle, sizeof(subtitle), "GTD / STORAGE ERROR");
    else {
        snprintf(subtitle, sizeof(subtitle), "GTD / %d INBOX / %d TODAY",
                 todo_count(TodoBucket::Inbox), todo_count(TodoBucket::Today));
    }
    c.gui_page("TODO", subtitle);
    todo_draw_tabs(c);
    todo_draw_list(c);
    todo_draw_capture_button(c);
}

static void todo_draw_question(PocketOSAppContext& c, const char* title,
                               const char* question, const char* left,
                               const char* right) {
    c.gui_page("PROCESS INBOX", "DECIDE ONCE");
    c.gui_panel(22, 92, c.width() - 44, 114, 24, true);
    if (TODO_PROCESS_INDEX >= 0 && TODO_PROCESS_INDEX < TODO_MAX_ITEMS) {
        c.center_text(TODO_DB.items[TODO_PROCESS_INDEX].text, 126,
                      PocketOSTextSize::Small,
                      c.theme_color(PocketOSThemeColor::Text));
    }
    c.center_text(title, 234, PocketOSTextSize::Small,
                  c.theme_color(PocketOSThemeColor::TextMuted));
    c.center_text(question, 269, PocketOSTextSize::Normal,
                  c.theme_color(PocketOSThemeColor::Text));
    c.gui_button(24, 326, (c.width() - 60) / 2, 58, left, false, false);
    c.gui_button(36 + (c.width() - 60) / 2, 326,
                 (c.width() - 60) / 2, 58, right, false, true);
}

static void todo_draw_delegate_days(PocketOSAppContext& c) {
    c.gui_page("WAITING FOR", TODO_PROCESS_INDEX >= 0
        ? TODO_DB.items[TODO_PROCESS_INDEX].waiting_for : "");
    c.center_text("REMIND ME IN", 112, PocketOSTextSize::Small,
                  c.theme_color(PocketOSThemeColor::TextMuted));
    char days[24];
    snprintf(days, sizeof(days), "%d DAYS", TODO_REMINDER_DAYS);
    c.center_text(days, 158, PocketOSTextSize::Big, TODO_ACCENT);
    c.gui_button(30, 244, 74, 54, "-", false, false);
    c.gui_button(c.width() - 104, 244, 74, 54, "+", false, false);
    c.gui_button(30, 318, 62, 48, "1D", false, TODO_REMINDER_DAYS == 1);
    c.gui_button(104, 318, 62, 48, "3D", false, TODO_REMINDER_DAYS == 3);
    c.gui_button(178, 318, 62, 48, "7D", false, TODO_REMINDER_DAYS == 7);
    c.gui_button(252, 318, 84, 48, "14D", false, TODO_REMINDER_DAYS == 14);
    c.gui_button(70, 383, c.width() - 140, 50, "SAVE", false, true);
}

static const char* todo_alpha_row(int row) {
    static const char* rows[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    return rows[row];
}

static const char* todo_number_row(int row) {
    static const char* rows[] = {"1234567890", "-/:;()$&@", ".,?!'_"};
    return rows[row];
}

static int todo_row_length(const char* row) {
    return static_cast<int>(strlen(row));
}

static void todo_draw_keyboard_row(PocketOSAppContext& c, int y,
                                   const char* keys, bool shift) {
    const int n = todo_row_length(keys);
    const int gap = 3;
    const int margin = 6;
    const int w = (c.width() - margin * 2 - gap * (n - 1)) / n;
    for (int i = 0; i < n; ++i) {
        char label[2] = {keys[i], 0};
        if (!shift && label[0] >= 'A' && label[0] <= 'Z') label[0] += 'a' - 'A';
        c.fill_rect(margin + i * (w + gap), y, w, 40, 8,
                    c.theme_color(PocketOSThemeColor::Surface));
        todo_draw_center(c, margin + i * (w + gap), y + 12, w, label,
                         PocketOSTextSize::Small,
                         c.theme_color(PocketOSThemeColor::Text));
    }
}

static void todo_draw_keyboard(PocketOSAppContext& c) {
    const char* title = TODO_INPUT == TodoInput::Capture ? "CAPTURE" : "WAITING FOR";
    c.gui_page(title, TODO_INPUT == TodoInput::Capture ? "STRAIGHT TO INBOX" : "WHO OWNS THE BALL?");
    c.gui_panel(10, 73, c.width() - 20, 62, 14, true);
    c.text(20, 94, PocketOSTextSize::Small,
           TODO_EDIT[0] ? c.theme_color(PocketOSThemeColor::Text)
                        : c.theme_color(PocketOSThemeColor::TextMuted),
           TODO_EDIT[0] ? TODO_EDIT : (TODO_INPUT == TodoInput::Capture ? "What popped up?" : "Name / person / team"));

    for (int row = 0; row < 3; ++row) {
        const char* keys = TODO_NUMBERS ? todo_number_row(row) : todo_alpha_row(row);
        todo_draw_keyboard_row(c, 151 + row * 45, keys, TODO_SHIFT && !TODO_NUMBERS);
    }

    c.gui_button(6, 289, 52, 42, TODO_NUMBERS ? "ABC" : "123", false, false);
    c.gui_button(62, 289, 50, 42, TODO_SHIFT ? "UP" : "up", false, TODO_SHIFT);
    c.gui_button(116, 289, 126, 42, "SPACE", false, false);
    c.gui_button(246, 289, 58, 42, "DEL", false, false);
    c.gui_button(308, 289, c.width() - 314, 42, "X", false, false);
    c.gui_button(20, 349, c.width() - 40, 56, "DONE", false, true);
}

static void todo_alert_due(PocketOSAppContext& c) {
    for (int i = 0; i < TODO_MAX_ITEMS; ++i) {
        if (TODO_DUE_ALERTED[i] || !todo_reminder_due(c, TODO_DB.items[i])) continue;
        TODO_DUE_ALERTED[i] = true;
        char message[TODO_TEXT_BYTES + TODO_WHO_BYTES + 4];
        snprintf(message, sizeof(message), "%s / %s",
                 TODO_DB.items[i].waiting_for[0] ? TODO_DB.items[i].waiting_for : "Waiting",
                 TODO_DB.items[i].text);
        c.alert("WAITING DUE", message, 5000, TODO_ACCENT);
        break;
    }
}

static void todo_init(PocketOSAppContext& c) {
    TODO_VIEW = TodoView::Tabs;
    TODO_TAB = TodoBucket::Inbox;
    TODO_PROCESS_INDEX = -1;
    TODO_INPUT = TodoInput::None;
    memset(TODO_SCROLL, 0, sizeof(TODO_SCROLL));
    memset(TODO_DUE_ALERTED, 0, sizeof(TODO_DUE_ALERTED));
    todo_load(c);
}

static void todo_update(PocketOSAppContext& c) {
    c.clear(c.theme_color(PocketOSThemeColor::Background));
    todo_alert_due(c);
    switch (TODO_VIEW) {
        case TodoView::Tabs:
            todo_draw_tabs_view(c);
            break;
        case TodoView::ProcessActionable:
            todo_draw_question(c, "FIRST QUESTION", "ACTIONABLE?", "NO", "YES");
            break;
        case TodoView::ProcessRemember:
            todo_draw_question(c, "NOT ACTIONABLE", "REMEMBER IT?", "DELETE", "MEMORY");
            break;
        case TodoView::ProcessByMe:
            todo_draw_question(c, "ACTIONABLE", "BY ME?", "DELEGATE", "YES");
            break;
        case TodoView::DelegateWho:
            todo_begin_input(TodoInput::WaitingFor);
            todo_draw_keyboard(c);
            break;
        case TodoView::DelegateDays:
            todo_draw_delegate_days(c);
            break;
        case TodoView::Keyboard:
            todo_draw_keyboard(c);
            break;
    }
}

static void todo_finish_processing(PocketOSAppContext& c, const char* title,
                                   const char* message) {
    todo_save(c);
    TODO_VIEW = TodoView::Tabs;
    TODO_TAB = TodoBucket::Inbox;
    TODO_PROCESS_INDEX = -1;
    c.alert(title, message, 2400, TODO_ACCENT);
    c.invalidate();
}

static bool todo_tab_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type == PocketOSEventType::SwipeUp || event.type == PocketOSEventType::SwipeDown) {
        const int count = todo_count(TODO_TAB);
        int& scroll = TODO_SCROLL[todo_bucket_index(TODO_TAB)];
        if (event.type == PocketOSEventType::SwipeUp && scroll + 1 < count) ++scroll;
        if (event.type == PocketOSEventType::SwipeDown && scroll > 0) --scroll;
        c.invalidate();
        return true;
    }
    if (event.type != PocketOSEventType::Tap) return false;

    if (event.y >= 67 && event.y < 105) {
        const int gap = 3;
        const int margin = 8;
        const int w = (c.width() - margin * 2 - gap * 4) / 5;
        for (int i = 0; i < 5; ++i) {
            const int x = margin + i * (w + gap);
            if (event.x >= x && event.x < x + w) {
                TODO_TAB = static_cast<TodoBucket>(i);
                c.invalidate();
                return true;
            }
        }
    }

    if (TODO_TAB == TodoBucket::Inbox && event.y >= c.height() - 63) {
        todo_begin_input(TodoInput::Capture);
        c.invalidate();
        return true;
    }

    const int row_y = 116;
    const int row_h = 54;
    if (event.y >= row_y && event.y < c.height() - 58) {
        const int row = (event.y - row_y) / row_h;
        const int scroll = TODO_SCROLL[todo_bucket_index(TODO_TAB)];
        const int index = todo_nth(TODO_TAB, scroll + row);
        if (index < 0) return false;

        if (TODO_TAB == TodoBucket::Inbox) {
            TODO_PROCESS_INDEX = index;
            TODO_VIEW = TodoView::ProcessActionable;
        } else if (TODO_TAB == TodoBucket::Today) {
            todo_move(index, TodoBucket::Finished);
            todo_save(c);
            c.beep(880, 24);
            c.alert("DONE", TODO_DB.items[index].text, 1600, TODO_ACCENT);
        } else if (TODO_TAB == TodoBucket::Delegated) {
            todo_move(index, TodoBucket::Today);
            TODO_DB.items[index].reminder_days = 0;
            TODO_DB.items[index].waiting_for[0] = 0;
            todo_save(c);
            c.alert("BACK TO YOU", TODO_DB.items[index].text, 1800, TODO_ACCENT);
        } else if (TODO_TAB == TodoBucket::Memory) {
            todo_move(index, TodoBucket::Inbox);
            todo_save(c);
            c.alert("INBOX", "Memory returned for processing", 1800, TODO_ACCENT);
        } else {
            todo_remove(index);
            todo_save(c);
            c.alert("CLEARED", "Finished item removed", 1400, TODO_ACCENT);
        }
        c.invalidate();
        return true;
    }
    return false;
}

static bool todo_question_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap || event.y < 316 || event.y >= 396)
        return false;
    if (TODO_PROCESS_INDEX < 0 || TODO_PROCESS_INDEX >= TODO_MAX_ITEMS) {
        TODO_VIEW = TodoView::Tabs;
        return true;
    }
    const bool left = event.x < c.width() / 2;

    if (TODO_VIEW == TodoView::ProcessActionable) {
        TODO_VIEW = left ? TodoView::ProcessRemember : TodoView::ProcessByMe;
    } else if (TODO_VIEW == TodoView::ProcessRemember) {
        if (left) {
            todo_remove(TODO_PROCESS_INDEX);
            todo_finish_processing(c, "DELETED", "Not actionable. Not needed.");
        } else {
            todo_move(TODO_PROCESS_INDEX, TodoBucket::Memory);
            todo_finish_processing(c, "MEMORY", "Saved for later reference");
        }
    } else if (TODO_VIEW == TodoView::ProcessByMe) {
        if (left) {
            TODO_VIEW = TodoView::DelegateWho;
        } else {
            todo_move(TODO_PROCESS_INDEX, TodoBucket::Today);
            todo_finish_processing(c, "TODAY", "Next action added");
        }
    }
    c.invalidate();
    return true;
}

static bool todo_delegate_days_event(PocketOSAppContext& c,
                                     const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap) return false;
    if (event.y >= 238 && event.y < 306) {
        if (event.x < c.width() / 2) --TODO_REMINDER_DAYS;
        else ++TODO_REMINDER_DAYS;
        if (TODO_REMINDER_DAYS < 1) TODO_REMINDER_DAYS = 1;
        if (TODO_REMINDER_DAYS > 30) TODO_REMINDER_DAYS = 30;
        c.invalidate();
        return true;
    }
    if (event.y >= 310 && event.y < 374) {
        if (event.x < 98) TODO_REMINDER_DAYS = 1;
        else if (event.x < 172) TODO_REMINDER_DAYS = 3;
        else if (event.x < 246) TODO_REMINDER_DAYS = 7;
        else TODO_REMINDER_DAYS = 14;
        c.invalidate();
        return true;
    }
    if (event.y >= 378 && event.y < 440 && TODO_PROCESS_INDEX >= 0) {
        TodoItem& item = TODO_DB.items[TODO_PROCESS_INDEX];
        item.bucket = TodoBucket::Delegated;
        item.reminder_days = static_cast<uint16_t>(TODO_REMINDER_DAYS);
        item.reminder_started_ms = c.millis();
        todo_finish_processing(c, "DELEGATED", "Waiting-for reminder saved");
        return true;
    }
    return false;
}

static bool todo_keyboard_key(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap) return false;
    if (event.y >= 151 && event.y < 286) {
        const int row = (event.y - 151) / 45;
        if (row < 0 || row > 2) return false;
        const char* keys = TODO_NUMBERS ? todo_number_row(row) : todo_alpha_row(row);
        const int n = todo_row_length(keys);
        const int gap = 3;
        const int margin = 6;
        const int w = (c.width() - margin * 2 - gap * (n - 1)) / n;
        for (int i = 0; i < n; ++i) {
            const int x = margin + i * (w + gap);
            if (event.x >= x && event.x < x + w) {
                char value = keys[i];
                if (!TODO_NUMBERS && !TODO_SHIFT && value >= 'A' && value <= 'Z')
                    value += 'a' - 'A';
                todo_append_char(value);
                c.invalidate();
                return true;
            }
        }
    }
    if (event.y >= 286 && event.y < 338) {
        if (event.x < 60) TODO_NUMBERS = !TODO_NUMBERS;
        else if (event.x < 114) TODO_SHIFT = !TODO_SHIFT;
        else if (event.x < 244) todo_append_char(' ');
        else if (event.x < 306) todo_backspace();
        else {
            TODO_VIEW = TodoInput::Capture == TODO_INPUT ? TodoView::Tabs : TodoView::ProcessByMe;
            TODO_INPUT = TodoInput::None;
        }
        c.invalidate();
        return true;
    }
    if (event.y >= 343 && event.y < 415) {
        if (TODO_EDIT_LEN <= 0) {
            c.beep(220, 40);
            c.alert("EMPTY", "Type something first", 1500, TODO_ACCENT);
            return true;
        }
        if (TODO_INPUT == TodoInput::Capture) {
            const int index = todo_allocate();
            if (index < 0) {
                c.alert("FULL", "48 item limit reached", 2200, TODO_ACCENT);
            } else {
                TodoItem& item = TODO_DB.items[index];
                item.bucket = TodoBucket::Inbox;
                todo_copy(item.text, sizeof(item.text), TODO_EDIT);
                todo_save(c);
                c.beep(760, 20);
                c.alert("INBOX", TODO_EDIT, 1600, TODO_ACCENT);
            }
            TODO_VIEW = TodoView::Tabs;
            TODO_TAB = TodoBucket::Inbox;
            TODO_INPUT = TodoInput::None;
        } else if (TODO_INPUT == TodoInput::WaitingFor && TODO_PROCESS_INDEX >= 0) {
            todo_copy(TODO_DB.items[TODO_PROCESS_INDEX].waiting_for,
                      sizeof(TODO_DB.items[TODO_PROCESS_INDEX].waiting_for), TODO_EDIT);
            TODO_REMINDER_DAYS = 3;
            TODO_VIEW = TodoView::DelegateDays;
            TODO_INPUT = TodoInput::None;
        }
        c.invalidate();
        return true;
    }
    return false;
}

static bool todo_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    switch (TODO_VIEW) {
        case TodoView::Tabs:
            return todo_tab_event(c, event);
        case TodoView::ProcessActionable:
        case TodoView::ProcessRemember:
        case TodoView::ProcessByMe:
            return todo_question_event(c, event);
        case TodoView::DelegateWho:
            TODO_VIEW = TodoView::Keyboard;
            TODO_INPUT = TodoInput::WaitingFor;
            return true;
        case TodoView::DelegateDays:
            return todo_delegate_days_event(c, event);
        case TodoView::Keyboard:
            return todo_keyboard_key(c, event);
    }
    return false;
}

#endif
