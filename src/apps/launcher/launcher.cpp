// ----------------------------------------------------------------------------
// LAUNCHER
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_LAUNCHER
constexpr uint16_t LAUNCHER_ACCENT = 0x259F;
constexpr int LAUNCHER_COLUMNS = 3;
constexpr int LAUNCHER_ROWS = 3;
constexpr int LAUNCHER_TOP = 55;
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

// One geometry contract for painting, press feedback and tap routing.
// Keep the 3x3 launcher on normal displays; reduce rows on short targets.
struct LauncherLayout {
    int width, height, rows, page_size, page_count, dots, bottom;
    int grid_left=0, grid_width=0, compact_tile_height=0;
    static constexpr int compact_gap=9;
    LauncherLayout(PocketOSAppContext& c, int total)
        : width(c.width()), height(c.height()) {
        const int available = height - LAUNCHER_TOP;
        // Reserve room for a readable label and icon before adding a row.
        rows = available >= 240 ? LAUNCHER_ROWS : (available >= 125 ? 2 : 1);
        page_size = LAUNCHER_COLUMNS * rows;
        page_count = total > 1 ? (total - 1 + page_size - 1) / page_size : 1;
        dots = page_count > 1 && available >= 45 ? 22 : 0;
        bottom = height - dots;
        grid_width = width;
        // Wide displays: preserve vertical sizing, rather than distributing
        // the three columns across the whole screen. Nine pixels matches the
        // top clearance (3 below the titlebar plus 6 inside the first cell).
        if (height > 160 && width*2 >= height*3) {
            const int cell = (bottom-LAUNCHER_TOP)/rows;
            const auto font = cell >= 175 ? PocketOSTextSize::Normal : PocketOSTextSize::Small;
            const int gap = cell >= 175 ? 8 : 5;
            int tile = cell - 12 - gap - c.text_height(font);
            if (tile > 180) tile = 180;
            const int desired = LAUNCHER_COLUMNS*(tile*7/6+compact_gap);
            if (tile > 0 && desired < width) {
                compact_tile_height = tile;
                grid_width = desired;
                grid_left = (width-grid_width)/2;
            }
        }
    }
    int x(int column) const { return grid_left + column * grid_width / LAUNCHER_COLUMNS; }
    int y(int row) const { return LAUNCHER_TOP + row * (bottom - LAUNCHER_TOP) / rows; }
    // Never draw a dot that actually means "next" or "previous".
    // Prefer direct page selection; a narrow footer gets explicit arrows.
    bool direct_pages() const { return width / page_count >= 18; }
    int dot_count() const { return direct_pages() ? page_count : 3; }
    int dot_pitch() const {
        const int pitch=width/dot_count();
        return pitch<28?pitch:28;
    }
    int dot_left() const { return (width - dot_count() * dot_pitch()) / 2; }
    int dot_x(int i) const { return dot_left() + i * dot_pitch() + dot_pitch()/2; }
    int footer_page(int px, int py, int current) const {
        if (!valid() || !dots || py < bottom || py >= height ||
            dot_pitch() < 1 || px < dot_left() ||
            px >= dot_left() + dot_count()*dot_pitch()) return -1;
        const int i=(px-dot_left())/dot_pitch();
        if (direct_pages()) return i;
        if (i==0) return (current+page_count-1)%page_count;
        if (i==2) return (current+1)%page_count;
        return -1;
    }
    bool valid() const { return width >= LAUNCHER_COLUMNS && bottom > LAUNCHER_TOP; }
    int slot_at(int px, int py) const {
        if (!valid() || px < 0 || px >= width || py < LAUNCHER_TOP || py >= bottom)
            return -1;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < LAUNCHER_COLUMNS; ++column)
                if (px >= x(column) && px < x(column + 1) &&
                    py >= y(row) && py < y(row + 1))
                    return row * LAUNCHER_COLUMNS + column;
        return -1;
    }
};

static uint16_t launcher_icon_color(uint16_t tile) {
    // White pixel icons on the default blue in both themes. Custom bright
    // accent palettes get dark icons instead to keep them distinguishable.
    const int r = ((tile >> 11) & 31) * 255 / 31;
    const int g = ((tile >> 5) & 63) * 255 / 63;
    const int b = (tile & 31) * 255 / 31;
    return (77*r + 150*g + 29*b) / 256 >= 150 ? 0x0000 : 0xFFFF;
}

static void launcher_fit_label(PocketOSAppContext& c, const char* label,
                               PocketOSTextSize size, int width,
                               char (&out)[40]) {
    snprintf(out, sizeof(out), "%s", label);
    if (c.text_width(out, size) <= width) return;
    if (c.text_width("...", size) > width) { out[0] = 0; return; }
    int n = (int)strlen(out);
    if (n > (int)sizeof(out) - 4) n = sizeof(out) - 4;
    for (; n >= 0; --n) {
        out[n] = '.';
        out[n + 1] = '.';
        out[n + 2] = '.';
        out[n + 3] = '\0';
        if (c.text_width(out, size) <= width) return;
    }
    out[0] = 0;
}

static void launcher_update(PocketOSAppContext& c) {
    const int total = c.service_int("APPMGR", "count");
#if POCKET_OS_APP_SPECTACLE
    const int app_count = total > 0 ? total - 1 : 0;
    // Compact two-app target: preserve the normal launcher on larger displays.
    if (c.height() <= 160 && app_count == 1) {
        c.clear(c.theme_color(BG0));
        c.fill_rect(16, 51, c.width()-32, 54, 9, c.theme_color(ACC1));
        c.draw_image_scaled(pocket_os_app_icon("SPECTACLE"), 26, 62, 32, 32, c.theme_color(BG0));
        c.text(68, 68, PocketOSTextSize::Small, c.theme_color(BG0), "SPECTACLE");
        c.center_text("ENTER / SPACE", 112, PocketOSTextSize::Small, c.theme_color(STD1));
        return;
    }
#endif
    const LauncherLayout layout(c, total);
    const int page_count = layout.page_count;
    if (LAUNCHER_PAGE >= page_count) LAUNCHER_PAGE = page_count - 1;
    c.clear(c.theme_color(BG0));
    if (!layout.valid()) return;
    const bool touching = c.service_bool("INPUT", "touching");
    const int pressed_slot = touching ? layout.slot_at(
        c.service_int("INPUT", "x", -1), c.service_int("INPUT", "y", -1)) : -1;
    for (int slot = 0; slot < layout.page_size; ++slot) {
        const int item = 1 + LAUNCHER_PAGE * layout.page_size + slot;
        if (item >= total) break;
        char key[24];
        snprintf(key, sizeof(key), "item%d_id", item);
        const char* id = c.service_string("APPMGR", key, "?");
        snprintf(key, sizeof(key), "item%d_name", item);
        const char* display_name = c.service_string("APPMGR", key, id);
        const int column = slot % LAUNCHER_COLUMNS;
        const int row = slot / LAUNCHER_COLUMNS;
        const int x = layout.x(column), y = layout.y(row);
        const int cell_width = layout.x(column + 1) - x;
        const int cell_height = layout.y(row + 1) - y;
        int center_x = x + cell_width / 2;
        const char* label = launcher_label(display_name);
        const int margin = layout.compact_tile_height ? LauncherLayout::compact_gap : (cell_width >= 60 ? 12 : 4);
        const int max_width = cell_width - margin;
        if (max_width < 1 || cell_height < 1) continue;
        PocketOSTextSize size = PocketOSTextSize::Small;
        if (cell_height >= 175 &&
            c.text_width(label, PocketOSTextSize::Normal) <= max_width)
            size = PocketOSTextSize::Normal;
        char fitted[40];
        launcher_fit_label(c, label, size, max_width, fitted);
        const int font_height = c.text_height(size);
        const bool show_label = fitted[0] && cell_height >= font_height + 12;
        const int gap = show_label ? (cell_height >= 175 ? 8 : 5) : 0;
        const int label_height = show_label ? font_height : 0;
        const int vertical_margin = cell_height >= 55 ? 12 : 2;
        int tile_height = cell_height - vertical_margin - gap - label_height;
        const int width_limit = max_width * 6 / 7;
        if (tile_height > width_limit) tile_height = width_limit;
        if (tile_height > 180) tile_height = 180;
        if (layout.compact_tile_height) tile_height = layout.compact_tile_height;
        if (tile_height < 1) continue;
        const int tile_width = tile_height * 7 / 6;
        // Center the visible tile bounds, not the padded cell bounds.
        const int tile_x = layout.compact_tile_height
            ? (layout.width - (LAUNCHER_COLUMNS*tile_width +
                  (LAUNCHER_COLUMNS-1)*LauncherLayout::compact_gap))/2
                  + column*(tile_width+LauncherLayout::compact_gap)
            : center_x - tile_width / 2;
        if (layout.compact_tile_height) center_x = tile_x + tile_width/2;
        const int tile_y = y + (cell_height - tile_height - gap - label_height) / 2;
        const int radius = tile_height / 6;
        const uint16_t tile_color = c.theme_color(slot == pressed_slot ? ACC0 : ACC1);
        c.fill_rect(tile_x, tile_y, tile_width, tile_height, radius, tile_color);
        // Rasterize paths at the final physical size; no bitmap enlargement.
        // Small icons and unknown application IDs keep the original mask fallback.
        const int vector_size = tile_height * 64 / 100;
        // Desktop targets retain one mask per visible slot. Embedded targets
        // default to a single scratch mask, keeping their existing RAM budget.
        static pocketos_launcher_icons::Raster masks[POCKETOS_LAUNCHER_ICON_CACHE_SLOTS];
        auto& icon_raster = masks[slot % POCKETOS_LAUNCHER_ICON_CACHE_SLOTS];
        const bool vector = c.height() > 160 && icon_raster.render(id, vector_size);
        const int fallback_size = tile_height * 55 / 100;
        const int icon_size = vector ? vector_size : (fallback_size > 0 ? fallback_size : 1);
        const int icon_x = tile_x + (tile_width - icon_size) / 2;
        const int icon_y = tile_y + (tile_height - icon_size) / 2;
        const uint16_t ink = launcher_icon_color(tile_color);
        if (vector) {
            const PocketOSSurface surface{PocketOSSurfaceFormat::Mask4Bpp,
                static_cast<uint16_t>(icon_size), static_cast<uint16_t>(icon_size),
                static_cast<size_t>((icon_size * icon_size + 1) / 2), icon_raster.pixels};
            const PocketOSImage image{PocketOSImageType::Mask, &surface};
            c.draw_image(image, icon_x, icon_y, 1, ink);
        } else {
            c.draw_image_scaled(pocket_os_app_icon(id), icon_x, icon_y,
                                icon_size, icon_size, ink);
        }
        if (show_label)
            c.text(center_x - c.text_width(fitted, size) / 2,
                   tile_y + tile_height + gap, size, c.theme_color(STD1), fitted);
    }
    if (layout.dots > 0) {
        if (layout.direct_pages()) {
            for (int i = 0; i < layout.dot_count(); ++i) {
                c.fill_circle(layout.dot_x(i),
                              c.height() - 10, i == LAUNCHER_PAGE ? 5 : 3,
                              i == LAUNCHER_PAGE ? c.theme_color(ACC1)
                                                  : c.theme_color(STD0));
            }
        } else if (layout.dot_pitch() >= 12) {
            const int y = layout.bottom+(layout.dots-c.text_height(PocketOSTextSize::Small))/2;
            const uint16_t ink=c.theme_color(STD1);
            c.text(layout.dot_x(0)-c.text_width("<",PocketOSTextSize::Small)/2,
                   y,PocketOSTextSize::Small,ink,"<");
            c.text(layout.dot_x(2)-c.text_width(">",PocketOSTextSize::Small)/2,
                   y,PocketOSTextSize::Small,ink,">");
            char counter[16];
            snprintf(counter,sizeof(counter),"%d/%d",LAUNCHER_PAGE+1,page_count);
            const int counter_width=c.text_width(counter,PocketOSTextSize::Small);
            if (counter_width<=layout.dot_pitch())
                c.text(layout.dot_x(1)-counter_width/2,y,
                       PocketOSTextSize::Small,ink,counter);
            else
                c.fill_circle(layout.dot_x(1),c.height()-10,3,c.theme_color(ACC1));
        }
    }
}

static bool launcher_event(PocketOSAppContext& c,
                           const PocketOSEvent& event) {
#if POCKET_OS_APP_SPECTACLE
    if (c.height() <= 160 && c.service_int("APPMGR", "count") == 2 &&
        event.type == PocketOSEventType::Tap) {
        if (event.x >= 16 && event.x < c.width()-16 &&
            event.y >= 51 && event.y < 105 && event.y < c.height())
            return c.launch_app("SPECTACLE");
        return false;
    }
#endif
    const int total = c.service_int("APPMGR", "count");
    const LauncherLayout layout(c, total);
    const int page_count = layout.page_count;
    if (LAUNCHER_PAGE >= page_count) LAUNCHER_PAGE = page_count - 1;
    if ((event.type == PocketOSEventType::SwipeUp ||
         event.type == PocketOSEventType::SwipeLeft) && page_count > 1) {
        LAUNCHER_PAGE = (LAUNCHER_PAGE + 1) % page_count;
        return true;
    }
    if ((event.type == PocketOSEventType::SwipeDown ||
         event.type == PocketOSEventType::SwipeRight) && page_count > 1) {
        LAUNCHER_PAGE = (LAUNCHER_PAGE + page_count - 1) % page_count;
        return true;
    }
    if (event.type != PocketOSEventType::Tap) return false;
    const int page = layout.footer_page(event.x, event.y, LAUNCHER_PAGE);
    if (page >= 0) {
        LAUNCHER_PAGE = page;
        return true;
    }
    const int slot = layout.slot_at(event.x, event.y);
    if (slot < 0) return false;
    const int item = 1 + LAUNCHER_PAGE * layout.page_size + slot;
    if (item >= total) return false;
    char key[24];
    snprintf(key, sizeof(key), "item%d_id", item);
    return c.launch_app(c.service_string("APPMGR", key, ""));
}
#endif
