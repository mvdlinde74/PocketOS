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
    ProcessFinished,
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
static bool TODO_STORAGE_READ_ONLY = false;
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
    if (TODO_STORAGE_READ_ONLY) return false;
    TODO_DB.checksum = todo_checksum(TODO_DB);
    TODO_STORAGE_OK = c.write_file(TODO_FILE, &TODO_DB, sizeof(TODO_DB));
    return TODO_STORAGE_OK;
}

static void todo_load(PocketOSAppContext& c) {
    size_t size = 0;
    // Read directly into static storage instead of putting a full database on
    // the loop-task stack. Never replace invalid or absent data on load.
    todo_zero_storage(&TODO_DB, sizeof(TODO_DB));
    const bool read = c.read_file(TODO_FILE, &TODO_DB, sizeof(TODO_DB), size);
    TODO_STORAGE_READ_ONLY = false;
    if (read &&
        size == sizeof(TODO_DB) && TODO_DB.magic == TODO_MAGIC &&
        TODO_DB.version == TODO_VERSION &&
        TODO_DB.checksum == todo_checksum(TODO_DB)) {
        TODO_STORAGE_OK = true;
        return;
    }
    todo_reset_database();
    // A readable but corrupt/unsupported file (or partial read) is preserved.
    // Legacy bool read cannot distinguish a missing file from an I/O failure.
    TODO_STORAGE_READ_ONLY = read || size != 0;
    TODO_STORAGE_OK = false;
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

struct TodoBox {
    int x, y, w, h;
    bool contains(const PocketOSEvent& e) const {
        return e.x >= x && e.x < x+w && e.y >= y && e.y < y+h;
    }
};

static void todo_label(PocketOSAppContext& c, TodoBox r, const char* text,
                       int height, uint16_t ink, bool left = false) {
    const auto style = PocketOSTextSize::Normal;
    if (height > r.h-4) height = r.h-4;
    if (height < 1 || r.w < 5) return;
    int width = c.text_width_at_height(text, style, height);
    if (width > r.w-4) {
        height = height*(r.w-4)/width;
        if (height < 1) return;
        width = c.text_width_at_height(text, style, height);
        while (width > r.w-4 && height > 1)
            width = c.text_width_at_height(text, style, --height);
    }
    c.text_at_height(r.x+(left ? 2 : (r.w-width)/2), r.y+(r.h-height)/2,
                     style, height, ink, text);
}

static void todo_button(PocketOSAppContext& c, TodoBox r, const char* label,
                        bool blue, int height = 32) {
    c.fill_rect(r.x,r.y,r.w,r.h,r.h/5,
                blue ? TODO_ACCENT : c.theme_color(PocketOSThemeColor::Surface));
    const int inset = r.w > 100 ? 10 : 2;
    todo_label(c,{r.x+inset,r.y,r.w-2*inset,r.h},label,height,blue ? 0xffff : c.theme_color(PocketOSThemeColor::Text));
}

static int todo_unit(PocketOSAppContext& c) {
    return c.height() >= 640 ? 84 : c.height() >= 460 ? 64 : 44;
}

static TodoBox todo_add(PocketOSAppContext& c) {
    const int u = todo_unit(c);
    const int margin = c.width()<600 ? c.width()/6 : c.width()/4;
    return {margin,c.height()-u-8,c.width()-2*margin,u};
}

static TodoBox todo_tab(PocketOSAppContext& c,int i) {
    const int w = (c.width()-10)/5;
    return {7+i*w,67,w-4,todo_unit(c)*3/4};
}

static void todo_draw_tabs(PocketOSAppContext& c) {
    for (int i=0; i<5; ++i)
        todo_button(c,todo_tab(c,i),todo_tab_name(static_cast<TodoBucket>(i),c.width()<800),
                    i==todo_bucket_index(TODO_TAB),c.width()<520 ? 16 : 30);
}

static void todo_draw_empty_inbox(PocketOSAppContext& c) {
    const int y = 80+todo_tab(c,0).h;
    const int h = todo_add(c).y-y-12;
    c.gui_panel(24,y,c.width()-48,h,24,true);
    todo_label(c,{24,y+h/8,c.width()-48,h/3},"0",72,TODO_ACCENT);
    todo_label(c,{24,y+h/2,c.width()-48,h/5},"INBOX ZERO",44,c.theme_color(PocketOSThemeColor::Text));
    todo_label(c,{24,y+7*h/10,c.width()-48,h/5},"HAPPY PLACE",30,c.theme_color(PocketOSThemeColor::TextMuted));
}

static void todo_draw_empty(PocketOSAppContext& c, const char* title,const char* subtitle) {
    const int y = 80+todo_tab(c,0).h;
    const int h = c.height()-y-16;
    c.gui_panel(24,y,c.width()-48,h,24,true);
    todo_label(c,{24,y+h/4,c.width()-48,h/4},title,44,c.theme_color(PocketOSThemeColor::Text));
    todo_label(c,{24,y+h/2,c.width()-48,h/4},subtitle,30,c.theme_color(PocketOSThemeColor::TextMuted));
}

static void todo_draw_row(PocketOSAppContext& c, int y, int index,
                          TodoBucket bucket) {
    const TodoItem& item = TODO_DB.items[index];
    const int x = 16;
    const int w = c.width() - 32;
    c.fill_rect(x, y, w, todo_unit(c)-6, 14, c.theme_color(PocketOSThemeColor::Surface));

    char prefix[6] = "";
    if (bucket == TodoBucket::Today) todo_copy(prefix, sizeof(prefix), "[ ]");
    else if (bucket == TodoBucket::Finished) todo_copy(prefix, sizeof(prefix), "[x]");
    else if (bucket == TodoBucket::Delegated) todo_copy(prefix, sizeof(prefix), "->");
    else if (bucket == TodoBucket::Memory) todo_copy(prefix, sizeof(prefix), "*");
    else todo_copy(prefix, sizeof(prefix), ">");

    const int h = todo_unit(c)-6;
    todo_label(c,{x+4,y,44,h},prefix,28,TODO_ACCENT);
    todo_label(c,{x+52,y,w-60,bucket==TodoBucket::Delegated ? h/2 : h},
               item.text,34,c.theme_color(PocketOSThemeColor::Text),true);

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
        todo_label(c,{x+52,y+h/2,w-60,h/2},detail,25,c.theme_color(PocketOSThemeColor::TextMuted),true);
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

    const int row_y = 75+todo_tab(c,0).h;
    const int row_h = todo_unit(c);
    const int available = todo_add(c).y-4-row_y;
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
    todo_button(c,todo_add(c),"+ New task",true,c.width()<600 ? 28 : 40);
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

static TodoBox todo_answer(PocketOSAppContext& c, bool left) {
    const int height = (c.height() - 80) / 5;
    const int half_width = (c.width() - 32) / 2;
    return {left ? 16 : 20 + half_width, 70 + 4 * height, half_width - 4, height};
}

static void todo_draw_question(PocketOSAppContext& c, const char* title,
                               const char* question, const char* left,
                               const char* right) {
    c.gui_page(TODO_VIEW == TodoView::ProcessFinished ? "FINISHED" : "PROCESS INBOX", "");
    const int h = (c.height()-80)/5;
    const int w = c.width()-32;
    c.gui_panel(16,70,w,2*h,20,true);
    if (TODO_PROCESS_INDEX >= 0 && TODO_PROCESS_INDEX < TODO_MAX_ITEMS)
        todo_label(c,{24,70,w-16,2*h},TODO_DB.items[TODO_PROCESS_INDEX].text,38,c.theme_color(PocketOSThemeColor::Text));
    todo_label(c,{16,70+2*h,w,h},title,30,c.theme_color(PocketOSThemeColor::TextMuted));
    todo_label(c,{16,70+3*h,w,h},question,42,c.theme_color(PocketOSThemeColor::Text));
    todo_button(c, todo_answer(c, true), left, false);
    todo_button(c, todo_answer(c, false), right, true);
}

static void todo_draw_delegate_days(PocketOSAppContext& c) {
    c.gui_page("WAITING FOR", TODO_PROCESS_INDEX >= 0
        ? TODO_DB.items[TODO_PROCESS_INDEX].waiting_for : "");
    const int h = (c.height()-80)/5;
    const int w = c.width()-24;
    todo_label(c,{12,70,w,h},"REMIND ME IN",30,c.theme_color(PocketOSThemeColor::TextMuted));
    char days[24];
    snprintf(days,sizeof(days),"%d DAYS",TODO_REMINDER_DAYS);
    todo_label(c,{12,70+h,w,h},days,44,TODO_ACCENT);
    for (int i=0;i<2;++i)
        todo_button(c,{12+i*w/2,70+2*h,w/2-4,h-5},i ? "+" : "-",true);
    const char* labels[] = {"1D","3D","7D","14D"};
    const int values[] = {1,3,7,14};
    for (int i=0;i<4;++i)
        todo_button(c,{12+i*w/4,70+3*h,w/4-4,h-5},labels[i],TODO_REMINDER_DAYS==values[i]);
    todo_button(c,{12,70+4*h,w,h-5},"Save",true);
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

// Special keys use control codes outside the printable keyboard range.
enum TodoKey { Shift=1, Mode, Cancel, Erase, Submit };
static TodoBox TODO_PRESSED_KEY{};
static float TODO_KEY_SCALE = 0.0f;
static bool TODO_KEY_GROWING = false;

static int todo_keyboard(PocketOSAppContext& c, const PocketOSEvent* tap) {
    const int width = c.width();
    const int gap = width >= 800 ? 8 : 4;
    const int pitch = (c.height()-66)/5;
    const int h = pitch-gap;
    const int top = c.height()-5*pitch;
    const int unit = (width-gap)/10;
    auto key = [&](TodoBox r, const char* label, int code, bool blue) {
        const int letter = unit < 64 ? unit*2/3 : 42;
        if (tap) {
            if (!r.contains(*tap)) return false;
            if (c.animations_enabled()) {
                TODO_PRESSED_KEY = r;
                TODO_KEY_GROWING = true;
                c.animate(TODO_KEY_SCALE, 0.0f, 0);
                c.animate(TODO_KEY_SCALE, 1.0f, 75);
            }
            return true;
        }

        int height = code > 32 ? letter : (unit < 64 ? 20 : 32);
        if (c.animations_enabled() && r.x == TODO_PRESSED_KEY.x &&
            r.y == TODO_PRESSED_KEY.y && r.w == TODO_PRESSED_KEY.w) {
            if (TODO_KEY_GROWING && TODO_KEY_SCALE >= 1.0f) {
                TODO_KEY_GROWING = false;
                c.animate(TODO_KEY_SCALE, 0.0f, 130);
            }
            const int grow = static_cast<int>((gap - 1) * TODO_KEY_SCALE + 0.5f);
            r.x -= grow / 2;
            r.y -= grow / 2;
            r.w += grow;
            r.h += grow;
            height += grow;
        }
        todo_button(c, r, label, blue, height);
        return false;
    };
    if (!tap) {
        c.gui_page(TODO_INPUT==TodoInput::Capture ? "CAPTURE" : "WAITING FOR","");
        TodoBox field{gap,top,width-2*unit-2*gap,h};
        c.fill_rect(field.x,field.y,field.w,h,h/5,c.theme_color(PocketOSThemeColor::Surface));
        field.x += gap;
        field.w -= 2*gap;
        const char* text = TODO_EDIT;
        const int size = h>60 ? 42 : h/2;
        while (*text && c.text_width_at_height(text,PocketOSTextSize::Normal,size)>field.w-6) ++text;
        if (!TODO_EDIT_LEN) text = TODO_INPUT==TodoInput::Capture ? "What popped up?" : "Name / team";
        todo_label(c,field,text,size,c.theme_color(TODO_EDIT_LEN ? PocketOSThemeColor::Text :
                                                   PocketOSThemeColor::TextMuted),true);
    }
    if (key({width-2*unit,top,2*unit-gap,h},"DEL",Erase,true)) return Erase;
    for (int row=0; row<3; ++row) {
        const char* keys = TODO_NUMBERS ? todo_number_row(row) : todo_alpha_row(row);
        const int n = todo_row_length(keys);
        const int start = (width-n*unit+gap)/2;
        const int y = top+(row+1)*pitch;
        if (row==2 && !TODO_NUMBERS &&
            key({gap,y,start-2*gap,h},"Shift",Shift,TODO_SHIFT)) return Shift;
        for (int i=0; i<n; ++i) {
            char label[2] = {keys[i],0};
            if (!TODO_NUMBERS && !TODO_SHIFT) label[0] += 'a'-'A';
            if (key({start+i*unit,y,unit-gap,h},label,label[0],false)) return label[0];
        }
    }
    const int y = top+4*pitch;
    if (key({gap,y,2*unit-gap,h},TODO_NUMBERS ? "ABC" : "123",Mode,true)) return Mode;
    if (key({gap+2*unit,y,2*unit-gap,h},"Cancel",Cancel,false)) return Cancel;
    if (key({gap+4*unit,y,4*unit-gap,h},"Space",' ',false)) return ' ';
    if (key({gap+8*unit,y,width-8*unit-2*gap,h},"Done",Submit,true)) return Submit;
    return 0;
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
    c.animate(TODO_KEY_SCALE, 0.0f, 0);
    TODO_KEY_GROWING = false;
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
        case TodoView::ProcessFinished:
            todo_draw_question(c, "FINISHED TASK", "What next?", "Delete", "Re-open");
            break;
        case TodoView::DelegateWho:
            todo_begin_input(TodoInput::WaitingFor);
            todo_keyboard(c,nullptr);
            break;
        case TodoView::DelegateDays:
            todo_draw_delegate_days(c);
            break;
        case TodoView::Keyboard:
            todo_keyboard(c,nullptr);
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

    for (int i=0; i<5; ++i) {
        if (todo_tab(c,i).contains(event)) {
            TODO_TAB = static_cast<TodoBucket>(i);
            c.invalidate();
            return true;
        }
    }
    if (TODO_TAB == TodoBucket::Inbox && todo_add(c).contains(event)) {
        todo_begin_input(TodoInput::Capture);
        c.invalidate();
        return true;
    }
    const int row_y = 75+todo_tab(c,0).h;
    const int row_h = todo_unit(c);
    if (event.y >= row_y && event.y < todo_add(c).y-4) {
        const int row = (event.y-row_y)/row_h;
        if (row >= (todo_add(c).y-4-row_y)/row_h || event.y >= row_y+(row+1)*row_h-6 ||
            event.x < 16 || event.x >= c.width()-16) return false;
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
            TODO_PROCESS_INDEX = index;
            TODO_VIEW = TodoView::ProcessFinished;
        }
        c.invalidate();
        return true;
    }
    return false;
}

static bool todo_question_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    if (event.type != PocketOSEventType::Tap) return false;
    const bool left = todo_answer(c, true).contains(event);
    if (!left && !todo_answer(c, false).contains(event)) return false;
    if (TODO_PROCESS_INDEX < 0 || TODO_PROCESS_INDEX >= TODO_MAX_ITEMS) {
        TODO_VIEW = TodoView::Tabs;
        return true;
    }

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
    } else if (TODO_VIEW == TodoView::ProcessFinished) {
        if (left) {
            todo_remove(TODO_PROCESS_INDEX);
            todo_finish_processing(c, "DELETED", "Finished task removed");
            TODO_TAB = TodoBucket::Finished;
        } else {
            todo_move(TODO_PROCESS_INDEX, TodoBucket::Inbox);
            todo_finish_processing(c, "RE-OPENED", "Task moved to Inbox");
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
    const int h = (c.height()-80)/5;
    if (h<=5 || event.y<70 || event.x<12 || event.x>=c.width()-12) return false;
    const int row = (event.y-70)/h;
    if ((event.y-70)%h >= h-5) return false;
    if (row==2) {
        if (event.x < c.width() / 2) --TODO_REMINDER_DAYS;
        else ++TODO_REMINDER_DAYS;
        if (TODO_REMINDER_DAYS < 1) TODO_REMINDER_DAYS = 1;
        if (TODO_REMINDER_DAYS > 30) TODO_REMINDER_DAYS = 30;
        c.invalidate();
        return true;
    }
    if (row==3) {
        const int values[] = {1,3,7,14};
        TODO_REMINDER_DAYS = values[(event.x-12)*4/(c.width()-24)];
        c.invalidate();
        return true;
    }
    if (row==4 && TODO_PROCESS_INDEX >= 0) {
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
    const int key = todo_keyboard(c,&event);
    if (!key) return false;
    if (key != Submit) {
        if (key == Mode) TODO_NUMBERS = !TODO_NUMBERS;
        else if (key == Shift) TODO_SHIFT = !TODO_SHIFT;
        else if (key == Erase) todo_backspace();
        else if (key == Cancel) {
            TODO_VIEW = TODO_INPUT == TodoInput::Capture ? TodoView::Tabs : TodoView::ProcessByMe;
            TODO_INPUT = TodoInput::None;
        } else todo_append_char(static_cast<char>(key));
        c.invalidate();
        return true;
    }
    {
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
}

static bool todo_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    switch (TODO_VIEW) {
        case TodoView::Tabs:
            return todo_tab_event(c, event);
        case TodoView::ProcessActionable:
        case TodoView::ProcessRemember:
        case TodoView::ProcessByMe:
        case TodoView::ProcessFinished:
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
