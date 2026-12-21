#pragma once

#include <stdint.h>

namespace pocketos_graphics { namespace native {
class Display
{
public:
    enum class PixelFormat : uint8_t
    {
        BPP1     = 1,
        BPP2     = 2,
        BPP4     = 4,
        BPP8     = 8,
        RGB565   = 16,
        RGB888   = 24,
        RGBA8888 = 32
    };

    Display(int res_x, int res_y, PixelFormat pf)
        : res_x_(res_x), res_y_(res_y), pf_(pf)
    {
    }

    virtual ~Display() = default;

    int get_resolution_x() const { return res_x_; }
    int get_resolution_y() const { return res_y_; }
    PixelFormat get_pixel_format() const { return pf_; }

    // Native pixel value; the display owns clipping and storage.
    virtual void set_pixel(int x, int y, uint32_t color) = 0;
    // Returns the native pixel value, or zero outside the display.
    virtual uint32_t get_pixel(int x, int y) const = 0;
    // Row-major, tightly packed, MSB first, multi-byte pixels big endian.
    virtual const void* pixels() const = 0;

    // Hardware Acceleration Interface
    // Coordinates and positive sizes are clipped by the caller.
    // All operations replace pixels in the native format.
    virtual void fill_span(int x, int y, int w, uint32_t color)
    {
        for (int i = 0; i < w; ++i)
            set_pixel(x + i, y, color);
    }

    virtual void fill_rect(int x, int y, int w, int h, uint32_t color)
    {
        if (w <= 0 || h <= 0) return;
        for (int i = 0; i < h; ++i)
            fill_span(x, y + i, w, color);
    }

    virtual void clear(uint32_t color)
    {
        fill_rect(0, 0, get_resolution_x(), get_resolution_y(), color);
    }

private:
    const int res_x_;
    const int res_y_;
    const PixelFormat pf_;
};

} } // namespace pocketos_graphics::native
