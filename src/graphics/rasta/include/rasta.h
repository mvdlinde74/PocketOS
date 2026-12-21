#pragma once

#include "display.h"
#include "font.h"

namespace pocketos_graphics { namespace native {
class Rasta
{
public:
    explicit Rasta(Display& display);
    void set_pixel(int x, int y, uint32_t color);
    void line(int x1, int y1, int x2, int y2, uint32_t color);
    void line_aa(int x1, int y1, int x2, int y2, uint32_t color);

    void clear(uint32_t color);
    void rect(int x, int y, int w, int h, uint32_t color);
    void fill_rect(int x, int y, int w, int h, uint32_t color);
    void circle(int x, int y, int r, uint32_t color);
    void circle_aa(int x, int y, int r, uint32_t color);
    void fill_circle(int x, int y, int r, uint32_t color);
    void fill_circle_aa(int x, int y, int r, uint32_t color);
    void triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t color);
    void fill_triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t color);

    // Text Interface
    void text(int x, int y, const char* text, uint32_t color,
              const Font& font, int scale = 1);
    int text_width(const char* text, const Font& font, int scale = 1) const;
    int text_height(const Font& font, int scale = 1) const;

private:
    Display& display_;
};

} } // namespace pocketos_graphics::native
