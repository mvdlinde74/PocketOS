#pragma once

#include <stddef.h>
#include <stdint.h>

// Packed mask samples are stored most-significant sample first. RGB565 surfaces
// store one native-endian uint16_t per pixel.
enum class PocketOSSurfaceFormat : uint8_t {
    Mask1Bpp = 1,
    Mask2Bpp = 2,
    Mask4Bpp = 4,
    Mask8Bpp = 8,
    RGB565 = 16
};

struct PocketOSSurface {
    PocketOSSurfaceFormat format = PocketOSSurfaceFormat::Mask1Bpp;
    uint16_t width = 0;
    uint16_t height = 0;
    size_t data_size = 0;
    const void* data = nullptr;
};

struct PocketOSFont {
    uint8_t char_start = 0;
    uint8_t char_end = 0;
    uint8_t atlas_columns = 0;
    uint8_t atlas_rows = 0;
    uint16_t cell_width = 0;
    uint16_t cell_height = 0;
    const uint8_t* advances = nullptr;
    const PocketOSSurface* atlas = nullptr;
};

enum class PocketOSImageType : uint8_t { Mask = 1, RGB565 = 2 };

// Images deliberately keep the small descriptor -> surface -> pixel-data
// hierarchy used by generated resource headers.
struct PocketOSImage {
    PocketOSImageType type = PocketOSImageType::Mask;
    const PocketOSSurface* surface = nullptr;
};

const PocketOSFont& pocket_os_system_font();
const PocketOSImage& pocket_os_crown_image();

