#pragma once

#include <stdint.h>

namespace pocketos_graphics { namespace native {
// Read-only, tightly packed, MSB-first alpha mask. All pointers must remain
// valid while drawing. The width table has count entries, or is null for
// fixed-width cells. A zero cell_width selects a single packed glyph row.
struct Font
{
    uint16_t atlas_width, atlas_height;
    uint16_t height, cell_width;
    uint8_t first, count, bpp;
    const uint8_t* data;
    uint32_t data_size;
    const uint8_t* widths;
    bool flash; // AVR: data and widths reside in PROGMEM; descriptor in RAM.
};

} } // namespace pocketos_graphics::native
