#pragma once
#include "pocketos/display_profile.h"

namespace pocketos_launcher {
// Geometry shared by painting and input, independent of orientation.
struct Layout {
    int width, height, columns, rows, page_size, page_count, dots, bottom;
    int tile_width, tile_height, cell_width, cell_height, grid_left, grid_top, top, gap, label_gap, icon, radius;
    int label_height, small_height;
    Layout(int w, int h, int total)
        : width(w), height(h) {
        const auto tokens = pocketos::launcher_display_tokens(width,height);
        label_height = tokens.normal_font;
        small_height = tokens.small_font;
        tile_width = tile_height = tokens.tile;
        gap = tokens.gap; label_gap = gap/2;
        icon = tokens.icon; radius = tokens.radius;
        top = tokens.titlebar + gap;
        cell_width = tile_width + gap;
        cell_height = tile_height + label_gap +
                      label_height + gap;
        columns = width > 0 ? (width + gap) / cell_width : 0;
#if defined(POCKETOS_NATIVE_TOUCH_UI)
        if (columns > 6) columns = 6;
#elif defined(SPECTACLE_TAB5)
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
        #if defined(POCKETOS_NATIVE_TOUCH_UI)
        const int max_pitch = gap*2 > 28 ? gap*2 : 28;
#else
        const int max_pitch = 28;
#endif
        return pitch<max_pitch?pitch:max_pitch;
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

} // namespace pocketos_launcher
