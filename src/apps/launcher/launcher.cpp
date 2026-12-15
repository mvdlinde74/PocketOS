// ----------------------------------------------------------------------------
// LAUNCHER
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_LAUNCHER
constexpr uint16_t LAUNCHER_ACCENT = 0x259F;
static int LAUNCHER_PAGE = 0;
static int LAUNCHER_FOCUS = 0;
static bool LAUNCHER_KEYBOARD = false;

static void launcher_init(PocketOSAppContext&) {
    LAUNCHER_PAGE = 0;
    LAUNCHER_FOCUS = 0;
    LAUNCHER_KEYBOARD = false;
}

static const char* launcher_label(const char* id) {
    if (!id) return "?";
    if (strcmp(id, "REGISTRY") == 0) return "REG";
    if (strcmp(id, "APPMGR") == 0) return "APPS";
    return id;
}

// Fixed pixel geometry shared by painting and input, independent of orientation.
struct LauncherLayout {
    int width, height, columns, rows, page_size, page_count, dots, bottom;
    int tile_width, tile_height, cell_width, cell_height, grid_left, grid_top, top, gap, label_gap, icon, radius;
    PocketOSTextSize label_size;
    LauncherLayout(PocketOSAppContext& c, int total)
        : width(c.width()), height(c.height()) {
        const auto tokens = pocketos::display_tokens(width,height);
        label_size = PocketOSTextSize::Normal;
        tile_width = tile_height = tokens.tile;
        gap = tokens.gap; label_gap = gap/2;
        icon = tokens.icon; radius = tokens.radius;
        top = tokens.titlebar + gap;
        cell_width = tile_width + gap;
        cell_height = tile_height + label_gap +
                      c.text_height(label_size) + gap;
        columns = width > 0 ? (width + gap) / cell_width : 0;
#ifdef SPECTACLE_TAB5
        // Tab5 has no physical page buttons. Limit the grid to five columns
        // so the standard app set spans multiple swipe-accessible pages.
        if (columns > 5) columns = 5;
#endif
        if (columns < 1) columns = 1;
        const int available = height - top;
        rows = (available + gap) / cell_height;
        if (rows < 1) rows = 1;
        const int count = total > 1 ? total - 1 : 0;
        dots = count > columns * rows ? tokens.small_font + gap : 0;
        bottom = height - dots;
        rows = (bottom - top + gap) / cell_height;
        if (rows < 1) rows = 1;
        page_size = columns * rows;
        page_count = count > 0 ? (count + page_size - 1) / page_size : 1;
        grid_left = (width - (columns * cell_width - gap)) / 2;
        grid_top = top;
    }
    int x(int column) const { return grid_left + column * cell_width; }
    int y(int row) const { return grid_top + row * cell_height; }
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
    bool valid() const { return grid_left >= 0 && grid_top >= top &&
        grid_top + rows * cell_height - gap <= bottom; }
    int slot_at(int px, int py) const {
        if (!valid() || px < 0 || px >= width || py < top || py >= bottom)
            return -1;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
                if (px >= x(column) && px < x(column) + tile_width &&
                    py >= y(row) && py < y(row) + cell_height - gap)
                    return row * columns + column;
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
    // Presentation only: preserve the registered application name and ID.
    for (size_t i = 0; out[i]; ++i) {
        char& ch = out[i];
        if (ch >= 'A' && ch <= 'Z' && i != 0) ch += 'a' - 'A';
        else if (ch >= 'a' && ch <= 'z' && i == 0) ch -= 'a' - 'A';
    }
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

static pocketos_launcher_icons::Raster* launcher_icon_masks() {
    static pocketos_launcher_icons::Raster masks[POCKETOS_LAUNCHER_ICON_CACHE_SLOTS];
    return masks;
}

// Compact single-app launcher: square tile and label, with shared hit bounds.
struct LauncherSingleTile {
    int x, y, side, label_y, hint_y;
    explicit LauncherSingleTile(PocketOSAppContext& c) {
        const int font = c.text_height(PocketOSTextSize::Normal);
        hint_y = c.height() - c.text_height(PocketOSTextSize::Small) - 2;
        const auto tokens = pocketos::display_tokens(c.width(),c.height());
        const int top = tokens.titlebar + tokens.gap;
        const int available = hint_y - top - font - 6;
        side = available < tokens.tile ? available : tokens.tile;
        if (side > c.width()) side = c.width();
        if (side < 0) side = 0;
        x = (c.width() - side) / 2;
        y = top;
        label_y = y + side + 3;
    }
    bool hit(int px, int py) const {
        return side > 0 && px >= x && px < x + side &&
               py >= y && py < y + side;
    }
};

static void launcher_update(PocketOSAppContext& c) {
    const int total = c.service_int("APPMGR", "count");
#if POCKET_OS_APP_SPECTACLE
    const int app_count = total > 0 ? total - 1 : 0;
    // Compact two-app target: preserve the normal launcher on larger displays.
    if (pocketos::display_profile(c.width(),c.height()) == pocketos::DisplayProfile::XS && app_count == 1) {
        c.clear(c.theme_color(BG0));
        const LauncherSingleTile tile(c);
        const uint16_t accent = static_cast<uint16_t>(c.service_int("APPMGR", "item1_accent", c.theme_color(ACC1)));
        if (tile.side > 0) {
            c.fill_rect(tile.x, tile.y, tile.side, tile.side, pocketos::display_tokens(c.width(),c.height()).radius, accent);
            const int desired = pocketos::display_tokens(c.width(),c.height()).icon;
            const int icon_size = desired < tile.side ? desired : tile.side;
            const int ix = tile.x + (tile.side-icon_size)/2;
            const int iy = tile.y + (tile.side-icon_size)/2;
            auto& mask = launcher_icon_masks()[0];
            const uint16_t ink = launcher_icon_color(accent);
            if (icon_size > 0 && mask.render("SPECTACLE", icon_size)) {
                const PocketOSSurface surface{PocketOSSurfaceFormat::Mask4Bpp,
                    static_cast<uint16_t>(icon_size), static_cast<uint16_t>(icon_size),
                    static_cast<size_t>((icon_size*icon_size+1)/2), mask.pixels};
                const PocketOSImage image{PocketOSImageType::Mask, &surface};
                c.draw_image(image, ix, iy, 1, ink);
            } else if (icon_size > 0) {
                c.draw_image_scaled(pocket_os_app_icon("SPECTACLE"), ix, iy,
                                    icon_size, icon_size, ink);
            }
            c.center_text("Spectacle", tile.label_y, PocketOSTextSize::Normal, c.theme_color(STD1));
        }
        c.center_text("ENTER / SPACE", tile.hint_y, PocketOSTextSize::Small, c.theme_color(STD1));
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
        const int column = slot % layout.columns;
        const int row = slot / layout.columns;
        const int tile_x = layout.x(column), tile_y = layout.y(row);
        const int tile_width = layout.tile_width, tile_height = layout.tile_height;
        const int center_x = tile_x + tile_width / 2;
        const auto size = layout.label_size;
        char fitted[40];
        launcher_fit_label(c, launcher_label(display_name), size, tile_width, fitted);
        const bool show_label = fitted[0] != 0;
        const int gap = layout.label_gap;
        const int radius = layout.radius;
        snprintf(key,sizeof(key),"item%d_accent",item);
        const uint16_t base=static_cast<uint16_t>(c.service_int("APPMGR",key,c.theme_color(ACC1)));
        const uint16_t accent=base?base:c.theme_color(ACC1);
        const uint16_t tile_color=slot==pressed_slot?
            static_cast<uint16_t>(((accent&0xF7DEu)>>1)+((accent&0xE79Cu)>>2)):accent;
        c.fill_rect(tile_x, tile_y, tile_width, tile_height, radius, tile_color);
        if (LAUNCHER_KEYBOARD && slot == LAUNCHER_FOCUS)
            c.rect(tile_x, tile_y, tile_width, tile_height, c.theme_color(STD1));
        // Rasterize paths at the final physical size; no bitmap enlargement.
        // Small icons and unknown application IDs keep the original mask fallback.
        const int vector_size = layout.icon;
        // Desktop targets retain one mask per visible slot. Embedded targets
        // default to a single scratch mask, keeping their existing RAM budget.
        auto& icon_raster = launcher_icon_masks()[slot % POCKETOS_LAUNCHER_ICON_CACHE_SLOTS];
        const bool vector = icon_raster.render(id, vector_size);
        const int fallback_size = layout.icon;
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
                              layout.bottom + layout.dots/2, i == LAUNCHER_PAGE ? 5 : 3,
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
                c.fill_circle(layout.dot_x(1),layout.bottom + layout.dots/2,3,c.theme_color(ACC1));
        }
    }
}

static bool launcher_event(PocketOSAppContext& c,
                           const PocketOSEvent& event) {
#if POCKET_OS_APP_SPECTACLE
    if (c.width() > 160 && c.height() <= 160 && c.service_int("APPMGR", "count") == 2 &&
        event.type == PocketOSEventType::Tap) {
        if (LauncherSingleTile(c).hit(event.x, event.y))
            return c.launch_app("SPECTACLE");
        return false;
    }
#endif
    const int total = c.service_int("APPMGR", "count");
    const LauncherLayout layout(c, total);
    const int page_count = layout.page_count;
    if (LAUNCHER_PAGE >= page_count) LAUNCHER_PAGE = page_count - 1;
    const int count = total > 1 ? total-1 : 0;
    if (event.type >= PocketOSEventType::KeyLeft &&
        event.type <= PocketOSEventType::KeyPreviousPage) {
        if (!count) return false;
        LAUNCHER_KEYBOARD = true;
        int index=LAUNCHER_PAGE*layout.page_size+LAUNCHER_FOCUS;
        if(index>=count) index=count-1;
        switch(event.type) {
            case PocketOSEventType::KeyLeft: --index; break;
            case PocketOSEventType::KeyRight: ++index; break;
            case PocketOSEventType::KeyUp: index-=layout.columns; break;
            case PocketOSEventType::KeyDown: index+=layout.columns; break;
            case PocketOSEventType::KeyNextPage:
                index=((LAUNCHER_PAGE+1)%page_count)*layout.page_size; break;
            case PocketOSEventType::KeyPreviousPage:
                index=((LAUNCHER_PAGE+page_count-1)%page_count)*layout.page_size; break;
            case PocketOSEventType::KeyActivate: {
                char key[24];
                snprintf(key,sizeof(key),"item%d_id",index+1);
                return c.launch_app(c.service_string("APPMGR",key,""));
            }
            default: break;
        }
        index=(index%count+count)%count;
        LAUNCHER_PAGE=index/layout.page_size;
        LAUNCHER_FOCUS=index%layout.page_size;
        return true;
    }
    if ((event.type == PocketOSEventType::SwipeUp ||
         event.type == PocketOSEventType::SwipeLeft) && page_count > 1) {
        LAUNCHER_KEYBOARD = false; LAUNCHER_FOCUS = 0;
        LAUNCHER_PAGE = (LAUNCHER_PAGE + 1) % page_count;
        return true;
    }
    if ((event.type == PocketOSEventType::SwipeDown ||
         event.type == PocketOSEventType::SwipeRight) && page_count > 1) {
        LAUNCHER_KEYBOARD = false; LAUNCHER_FOCUS = 0;
        LAUNCHER_PAGE = (LAUNCHER_PAGE + page_count - 1) % page_count;
        return true;
    }
    if (event.type != PocketOSEventType::Tap) return false;
    const int page = layout.footer_page(event.x, event.y, LAUNCHER_PAGE);
    if (page >= 0) {
        LAUNCHER_KEYBOARD = false; LAUNCHER_FOCUS = 0;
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
