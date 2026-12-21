// PocketOS vendored build: direct engine sources, no runtime dependency fetch.
#ifdef POCKETOS_NATIVE_ENGINE_STANDALONE
#define POCKETOS_ENGINE_BUILD 1
#else
#include "pocketos/settings.h"
#if !defined(POCKET_OS_FREESTANDING) || POCKET_OS_APP_FENIX
#define POCKETOS_ENGINE_BUILD 1
#endif
#endif
#ifdef POCKETOS_ENGINE_BUILD
#include "../include/rasta.h"
#include "../../engine_runtime.h"
#include <limits.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

namespace pocketos_graphics { namespace native {
namespace
{
template <class T> T minimum(T a, T b) { return a < b ? a : b; }
template <class T> T maximum(T a, T b) { return a > b ? a : b; }
template <class T> void exchange(T& a, T& b) { T tmp = a; a = b; b = tmp; }
}

Rasta::Rasta(Display& display) : display_(display)
{
}

void Rasta::set_pixel(int x, int y, uint32_t color)
{
    display_.set_pixel(x, y, color);
}

void Rasta::line(int x1, int y1, int x2, int y2, uint32_t color)
{
    const int dx = abs(x2 - x1);
    const int sx = x1 < x2 ? 1 : -1;
    const int dy = -abs(y2 - y1);
    const int sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    for (;;)
    {
        display_.set_pixel(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        const int e2 = err * 2;
        if (e2 >= dy) { err += dy; x1 += sx; }
        if (e2 <= dx) { err += dx; y1 += sy; }
    }
}

namespace
{
template <unsigned Range = 64>
uint32_t mix(uint32_t dst, uint32_t src, unsigned coverage)
{
    return (dst * (Range - coverage) + src * coverage + Range / 2) / Range;
}

template <unsigned Range = 64>
uint32_t blend(Display::PixelFormat pf, uint32_t dst, uint32_t src, unsigned coverage)
{
    using F = Display::PixelFormat;
    switch (pf)
    {
        case F::BPP1:
        case F::BPP2:
        case F::BPP4:
        case F::BPP8:
        {
            const uint32_t mask = (1u << unsigned(pf)) - 1;
            return mix<Range>(dst & mask, src & mask, coverage);
        }
        case F::RGB565:
            return (mix<Range>((dst >> 11) & 31, (src >> 11) & 31, coverage) << 11)
                 | (mix<Range>((dst >> 5) & 63, (src >> 5) & 63, coverage) << 5)
                 | mix<Range>(dst & 31, src & 31, coverage);
        case F::RGB888:
            return (mix<Range>((dst >> 16) & 255, (src >> 16) & 255, coverage) << 16)
                 | (mix<Range>((dst >> 8) & 255, (src >> 8) & 255, coverage) << 8)
                 | mix<Range>(dst & 255, src & 255, coverage);
        case F::RGBA8888:
        {
            // Opaque colors need only coverage mixing, not alpha division.
            if ((src & 255) == 255 && (dst & 255) == 255)
                return (mix<Range>((dst >> 24) & 255, (src >> 24) & 255, coverage) << 24)
                     | (mix<Range>((dst >> 16) & 255, (src >> 16) & 255, coverage) << 16)
                     | (mix<Range>((dst >> 8) & 255, (src >> 8) & 255, coverage) << 8)
                     | 255;

            // Straight-alpha source-over; coverage modulates source alpha.
            const uint32_t sa = (src & 255) * coverage;
            if (!sa) return dst;
            const uint32_t sw = sa * 255;
            const uint32_t dw = (dst & 255) * (Range * 255u - sa);
            const uint32_t total = sw + dw;
            uint32_t result = (total + Range * 255u / 2) / (Range * 255u);
            for (unsigned shift = 8; shift <= 24; shift += 8)
            {
                const uint32_t channel = (((src >> shift) & 255) * sw
                    + ((dst >> shift) & 255) * dw + total / 2) / total;
                result |= channel << shift;
            }
            return result;
        }
    }
    return dst;
}
}

void Rasta::line_aa(int x1, int y1, int x2, int y2, uint32_t color)
{
    // One-pixel-wide segment with round caps, sampled on an 8x8 grid.
    // Scan along the dominant axis and visit only nearby pixels.
    const bool steep = fabs(double(y2) - y1) > fabs(double(x2) - x1);
    if (steep) { exchange(x1, y1); exchange(x2, y2); }
    if (x1 > x2) { exchange(x1, x2); exchange(y1, y2); }

    const int width = steep ? display_.get_resolution_y() : display_.get_resolution_x();
    const int height = steep ? display_.get_resolution_x() : display_.get_resolution_y();
    if (width <= 0 || height <= 0) return;

    const double dx = double(x2) - x1;
    const double dy = double(y2) - y1;
    const double length2 = dx * dx + dy * dy;
    const int first = maximum(0, x1);
    const int last = minimum(width - 1, x2);
    for (int x = first; x <= last; ++x)
    {
        const double center = y1 + (dx ? (double(x) - x1) * dy / dx : 0.0);
        const double lo = maximum(0.0, floor(center) - 1);
        const double hi = minimum(double(height - 1), floor(center) + 2);
        if (lo > hi) continue;
        for (int y = int(lo); y <= int(hi); ++y)
        {
            // A pixel farther than 1.25 pixels from the infinite line
            // cannot contain any covered subsample (including the caps).
            const double cross = (double(x) - x1) * dy - (double(y) - y1) * dx;
            if (cross * cross > 1.5625 * length2) continue;

            unsigned coverage = 0;
            // Keep the 8x8 sample grid exactly. In sixteenth-pixel units
            // the squared radius is 64. Use bounded integer dot/cross tests
            // instead of 64 floating-point projections and divisions.
            // Large coordinates/segments retain the original reference path.
            if (dx <= 512 && fabs(dy) <= 512)
            {
                const int32_t vx = int32_t(dx), vy = int32_t(dy);
                const int32_t len = vx*vx + vy*vy;
                const int32_t px0 = int32_t((double(x)-x1)*16)-7;
                const int32_t py0 = int32_t((double(y)-y1)*16)-7;
                for (int sy = 0; sy < 8; ++sy)
                {
                    const int32_t py = py0+2*sy;
                    int32_t dot = px0*vx+py*vy;
                    int32_t c = px0*vy-py*vx;
                    for (int sx = 0; sx < 8; ++sx, dot+=2*vx, c+=2*vy)
                    {
                        const int32_t px = px0+2*sx;
                        if (dot <= 0 || !len)
                            coverage += px*px+py*py <= 64;
                        else if (dot >= 16*len)
                        {
                            const int32_t ex=px-16*vx, ey=py-16*vy;
                            coverage += ex*ex+ey*ey <= 64;
                        }
                        else
                        {
                            // Interior: distance² = cross² / length².
                            const int32_t lhs=c*c, rhs=64*len;
                            if (lhs<rhs) ++coverage;
                            else if (lhs==rhs)
                            {
                                // Preserve the reference's FP boundary tie.
                                const double fx=px/16.0, fy=py/16.0;
                                const double t=(fx*dx+fy*dy)/length2;
                                const double ex=fx-t*dx, ey=fy-t*dy;
                                coverage += ex*ex+ey*ey<=0.25;
                            }
                        }
                    }
                }
            }
            else
                for (int sy = 0; sy < 8; ++sy)
                    for (int sx = 0; sx < 8; ++sx)
                    {
                        const double px = double(x) - x1 + (2 * sx - 7) / 16.0;
                        const double py = double(y) - y1 + (2 * sy - 7) / 16.0;
                        const double t = length2 ? maximum(0.0, minimum(1.0,
                            (px * dx + py * dy) / length2)) : 0.0;
                        const double ex = px - t * dx, ey = py - t * dy;
                        if (ex * ex + ey * ey <= 0.25) ++coverage;
                    }
            if (!coverage) continue;
            const int tx = steep ? y : x, ty = steep ? x : y;
            const auto dst = display_.get_pixel(tx, ty);
            display_.set_pixel(tx, ty, blend(display_.get_pixel_format(), dst, color, coverage));
        }
    }
}

namespace
{
using Coord = int64_t;

void span(Display& display, Coord x0, Coord x1, Coord y, uint32_t color)
{
    if (y < 0 || y >= display.get_resolution_y()) return;
    x0 = maximum<Coord>(0, x0);
    x1 = minimum<Coord>(Coord(display.get_resolution_x()) - 1, x1);
    if (x0 <= x1)
        display.fill_span(int(x0), int(y), int(x1 - x0 + 1), color);
}

void covered_pixel(Display& display, int x, int y, uint32_t color, unsigned coverage)
{
    if (!coverage) return;
    if (coverage == 64 && display.get_pixel_format() == Display::PixelFormat::RGBA8888
        && (color & 255) == 255)
    {
        display.set_pixel(x, y, color);
        return;
    }
    display.set_pixel(x, y, blend(display.get_pixel_format(),
        display.get_pixel(x, y), color, coverage));
}

void draw_circle(Display& display, int cx, int cy, int r, uint32_t color,
                 bool filled, bool aa)
{
    if (r < 0) return;
    if (r == 0)
    {
        if (cx >= 0 && cx < display.get_resolution_x() &&
            cy >= 0 && cy < display.get_resolution_y())
        {
            if (aa) covered_pixel(display, cx, cy, color, 64);
            else display.set_pixel(cx, cy, color);
        }
        return;
    }

    // Outline: one-pixel annulus; fill: disk. Sample only boundary pixels.
    const double outer = filled ? double(r) : r + 0.5;
    const double inner = filled ? 0.0 : r - 0.5;
    const double outer2 = outer * outer, inner2 = inner * inner;
    const Coord extent = Coord(r) + (aa && !filled ? 1 : 0);
    const Coord x0 = maximum<Coord>(0, Coord(cx) - extent);
    const Coord y0 = maximum<Coord>(0, Coord(cy) - extent);
    const Coord x1 = minimum<Coord>(Coord(display.get_resolution_x()) - 1, Coord(cx) + extent);
    const Coord y1 = minimum<Coord>(Coord(display.get_resolution_y()) - 1, Coord(cy) + extent);

    // Exact 1/16-pixel circle samples fit in signed 32-bit arithmetic
    // for ordinary embedded radii. All half-pixel bounds are integral too.
    if (r <= 1024)
    {
        const int32_t outer16=16*r+(filled?0:8);
        const int32_t inner16=filled?0:16*r-8;
        const int32_t out2=outer16*outer16, in2=inner16*inner16;
        for (Coord y=y0; y<=y1; ++y)
        {
            const int32_t dy=int32_t(y-cy)*16, ay=dy<0?-dy:dy;
            const int32_t ny=maximum<int32_t>(0,ay-8), fy=ay+8;
            const int32_t near_y=ny*ny, far_y=fy*fy, d2y=dy*dy;
            for (Coord x=x0; x<=x1; ++x)
            {
                const int32_t dx=int32_t(x-cx)*16, ax=dx<0?-dx:dx;
                if (!aa)
                {
                    const int32_t d2=dx*dx+d2y;
                    if(d2>=in2 && d2<=out2)display.set_pixel(int(x),int(y),color);
                    continue;
                }
                const int32_t nx=maximum<int32_t>(0,ax-8), fx=ax+8;
                const int32_t nearest=nx*nx+near_y, farthest=fx*fx+far_y;
                if(nearest>out2 || farthest<in2)continue;
                unsigned coverage=0;
                if(nearest>=in2 && farthest<=out2)coverage=64;
                else
                    for(int sy=0;sy<8;++sy)
                    {
                        const int32_t py=dy+2*sy-7, py2=py*py;
                        for(int sx=0;sx<8;++sx)
                        {
                            const int32_t px=dx+2*sx-7;
                            const int32_t d2=px*px+py2;
                            coverage+=d2>=in2 && d2<=out2;
                        }
                    }
                covered_pixel(display,int(x),int(y),color,coverage);
            }
        }
        return;
    }
    for (Coord y = y0; y <= y1; ++y)
    {
        const double dy = double(y) - cy;
        for (Coord x = x0; x <= x1; ++x)
        {
            const double dx = double(x) - cx;
            const double d2 = dx * dx + dy * dy;
            if (!aa)
            {
                if (d2 >= inner2 && d2 <= outer2)
                    display.set_pixel(int(x), int(y), color);
                continue;
            }

            const double nx = maximum(0.0, fabs(dx) - 0.5);
            const double ny = maximum(0.0, fabs(dy) - 0.5);
            const double fx = fabs(dx) + 0.5;
            const double fy = fabs(dy) + 0.5;
            const double nearest = nx * nx + ny * ny;
            const double farthest = fx * fx + fy * fy;
            if (nearest > outer2 || farthest < inner2) continue;
            unsigned coverage = 0;
            if (nearest >= inner2 && farthest <= outer2)
                coverage = 64;
            else
                for (int sy = 0; sy < 8; ++sy)
                    for (int sx = 0; sx < 8; ++sx)
                    {
                        const double px = dx + (2 * sx - 7) / 16.0;
                        const double py = dy + (2 * sy - 7) / 16.0;
                        const double sample = px * px + py * py;
                        if (sample >= inner2 && sample <= outer2) ++coverage;
                    }
            covered_pixel(display, int(x), int(y), color, coverage);
        }
    }
}

double edge(int ax, int ay, int bx, int by, int x, int y)
{
    return (double(bx) - ax) * (double(y) - ay)
         - (double(by) - ay) * (double(x) - ax);
}
}

void Rasta::clear(uint32_t color)
{
    display_.clear(color);
}

void Rasta::rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0) return;
    const Coord right = Coord(x) + w - 1;
    const Coord bottom = Coord(y) + h - 1;
    span(display_, x, right, y, color);
    if (h > 1) span(display_, x, right, bottom, color);
    const Coord first = maximum<Coord>(0, Coord(y) + 1);
    const Coord last = minimum<Coord>(Coord(display_.get_resolution_y()) - 1, bottom - 1);
    const bool left_visible = x >= 0 && x < display_.get_resolution_x();
    const bool right_visible = w > 1 && right >= 0 && right < display_.get_resolution_x();
    for (Coord yy = first; yy <= last; ++yy)
    {
        if (left_visible) display_.set_pixel(x, int(yy), color);
        if (right_visible) display_.set_pixel(int(right), int(yy), color);
    }
}

void Rasta::fill_rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0) return;
    const Coord left = maximum<Coord>(0, x);
    const Coord top = maximum<Coord>(0, y);
    const Coord right = minimum<Coord>(display_.get_resolution_x(), Coord(x) + w);
    const Coord bottom = minimum<Coord>(display_.get_resolution_y(), Coord(y) + h);
    if (left < right && top < bottom)
        display_.fill_rect(int(left), int(top), int(right - left), int(bottom - top), color);
}

void Rasta::circle(int x, int y, int r, uint32_t color)
{
    draw_circle(display_, x, y, r, color, false, false);
}

void Rasta::circle_aa(int x, int y, int r, uint32_t color)
{
    draw_circle(display_, x, y, r, color, false, true);
}

void Rasta::fill_circle(int x, int y, int r, uint32_t color)
{
    draw_circle(display_, x, y, r, color, true, false);
}

void Rasta::fill_circle_aa(int x, int y, int r, uint32_t color)
{
    draw_circle(display_, x, y, r, color, true, true);
}

void Rasta::triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t color)
{
    line(x1, y1, x2, y2, color);
    line(x2, y2, x3, y3, color);
    line(x3, y3, x1, y1, color);
}

void Rasta::fill_triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t color)
{
    const double area = edge(x1, y1, x2, y2, x3, y3);
    if (area == 0)
    {
        triangle(x1, y1, x2, y2, x3, y3, color);
        return;
    }
    const int left = maximum(0, minimum(x1, minimum(x2, x3)));
    const int top = maximum(0, minimum(y1, minimum(y2, y3)));
    const int right = minimum(display_.get_resolution_x() - 1, maximum(x1, maximum(x2, x3)));
    const int bottom = minimum(display_.get_resolution_y() - 1, maximum(y1, maximum(y2, y3)));
    // Integer incremental edges and one horizontal span per scanline.
    // The bound guarantees that signed 32-bit products/sums cannot overflow.
    if(x1>=-8192&&x1<=8192&&x2>=-8192&&x2<=8192&&x3>=-8192&&x3<=8192&&
       y1>=-8192&&y1<=8192&&y2>=-8192&&y2<=8192&&y3>=-8192&&y3<=8192&&left<=right&&top<=bottom)
    {
        const int32_t sign=area>0?1:-1;
        const int32_t ax=sign*(y1-y2), bx=sign*(y2-y3), cx=sign*(y3-y1);
        const int32_t ay=sign*(x2-x1), by=sign*(x3-x2), cy=sign*(x1-x3);
        int32_t ar=ay*(top-y1)+ax*(left-x1);
        int32_t br=by*(top-y2)+bx*(left-x2);
        int32_t cr=cy*(top-y3)+cx*(left-x3);
        for(int y=top;y<=bottom;++y,ar+=ay,br+=by,cr+=cy)
        {
            int32_t a=ar,b=br,c=cr;
            int first=-1,last=-1;
            for(int x=left;x<=right;++x,a+=ax,b+=bx,c+=cx)
            {
                if(a>=0&&b>=0&&c>=0){if(first<0)first=x;last=x;}
                else if(first>=0)break;
            }
            if(first>=0)display_.fill_span(first,y,last-first+1,color);
        }
        return;
    }
    for (int y = top; y <= bottom; ++y)
    {
        for (int x = left; x <= right; ++x)
        {
            const double a = edge(x1, y1, x2, y2, x, y);
            const double b = edge(x2, y2, x3, y3, x, y);
            const double c = edge(x3, y3, x1, y1, x, y);
            if ((area > 0 && a >= 0 && b >= 0 && c >= 0) ||
                (area < 0 && a <= 0 && b <= 0 && c <= 0))
                display_.set_pixel(x, y, color);
        }
    }
}

namespace
{
uint8_t font_byte(const Font& font, const uint8_t* p)
{
#ifdef __AVR__
    if (font.flash) return pgm_read_byte(p);
#else
    (void)font;
#endif
    return *p;
}

bool valid_font(const Font& font)
{
    if (!font.data || !font.count || !font.height || !font.atlas_width ||
        font.atlas_height < font.height || unsigned(font.first) + font.count > 256u)
        return false;
    if (font.bpp != 1 && font.bpp != 2 && font.bpp != 4 && font.bpp != 8)
        return false;
    const uint64_t bits = uint64_t(font.atlas_width) * font.atlas_height * font.bpp;
    if (bits > UINT32_MAX || (bits + 7) / 8 > font.data_size) return false;
    if (!font.cell_width && !font.widths) return false;
    if (font.cell_width && (font.atlas_width / font.cell_width == 0 ||
        uint32_t(font.atlas_width / font.cell_width) * (font.atlas_height / font.height) < font.count))
        return false;
    return true;
}

struct Glyph
{
    uint32_t x, y;
    unsigned width, advance;
};

bool glyph(const Font& font, uint8_t ch, Glyph& g)
{
    if (ch < font.first || unsigned(ch - font.first) >= font.count)
        ch = '?';
    if (ch < font.first || unsigned(ch - font.first) >= font.count) return false;
    const unsigned index = ch - font.first;
    g.advance = font.widths ? font_byte(font, font.widths + index) : font.cell_width;
    if (font.cell_width)
    {
        const unsigned columns = font.atlas_width / font.cell_width;
        g.x = uint32_t(index % columns) * font.cell_width;
        g.y = uint32_t(index / columns) * font.height;
        g.width = font.cell_width;
    }
    else
    {
        g.x = g.y = 0;
        for (unsigned i = 0; i < index; ++i)
            g.x += font_byte(font, font.widths + i);
        g.width = g.advance;
    }
    return g.x + g.width <= font.atlas_width && g.y + font.height <= font.atlas_height;
}
}

void Rasta::text(int x, int y, const char* str, uint32_t color,
                 const Font& font, int scale)
{
    if (!str || scale <= 0 || !valid_font(font)) return;
    const Coord width = display_.get_resolution_x(), height = display_.get_resolution_y();
    Coord pen_x = x, pen_y = y;
    const unsigned mask = (1u << font.bpp) - 1;
    const bool opaque = display_.get_pixel_format() != Display::PixelFormat::RGBA8888 ||
                        (color & 255) == 255;
    for (; *str; ++str)
    {
        if (*str == '\r') continue;
        if (*str == '\n') { pen_x = x; pen_y += Coord(font.height) * scale; continue; }
        Glyph g;
        if (!glyph(font, uint8_t(*str), g)) continue;
        if (pen_x < width && pen_y < height && pen_x + Coord(g.width) * scale > 0 &&
            pen_y + Coord(font.height) * scale > 0)
        {
            for (unsigned sy = 0; sy < font.height; ++sy)
            {
                const Coord top = maximum<Coord>(0, pen_y + Coord(sy) * scale);
                const Coord bottom = minimum(height, pen_y + Coord(sy + 1u) * scale);
                if (top >= bottom) continue;
                for (unsigned sx = 0; sx < g.width; ++sx)
                {
                    const Coord left = maximum<Coord>(0, pen_x + Coord(sx) * scale);
                    const Coord right = minimum(width, pen_x + Coord(sx + 1u) * scale);
                    if (left >= right) continue;
                    const uint32_t bit = ((g.y + sy) * font.atlas_width + g.x + sx) * font.bpp;
                    const unsigned sample = (font_byte(font, font.data + bit / 8) >>
                        (8 - font.bpp - bit % 8)) & mask;
                    if (!sample) continue;
                    if (sample == mask && opaque)
                        display_.fill_rect(int(left), int(top), int(right - left), int(bottom - top), color);
                    else
                    {
                        const unsigned alpha = sample * (255u / mask);
                        for (Coord yy = top; yy < bottom; ++yy)
                            for (Coord xx = left; xx < right; ++xx)
                                display_.set_pixel(int(xx), int(yy), blend<255>(display_.get_pixel_format(),
                                    display_.get_pixel(int(xx), int(yy)), color, alpha));
                    }
                }
            }
        }
        pen_x += Coord(g.advance) * scale;
    }
}

int Rasta::text_width(const char* str, const Font& font, int scale) const
{
    if (!str || scale <= 0 || !valid_font(font)) return 0;
    Coord width = 0, line = 0;
    for (; *str; ++str)
    {
        if (*str == '\r') continue;
        if (*str == '\n') { width = maximum(width, line); line = 0; continue; }
        Glyph g;
        if (glyph(font, uint8_t(*str), g)) line += Coord(g.advance) * scale;
        if (line >= INT_MAX) return INT_MAX;
    }
    return int(maximum(width, line));
}

int Rasta::text_height(const Font& font, int scale) const
{
    if (scale <= 0 || !valid_font(font)) return 0;
    return int(minimum<Coord>(INT_MAX, Coord(font.height) * scale));
}

} } // namespace pocketos_graphics::native

#endif // POCKETOS_ENGINE_BUILD
