#pragma once
#include <stdint.h>

// Bounded native adaptations of Vincent Teuben's original engines:
// RASTA 624cc32cc7e5521e9ffc41d77cff378053fa0297, src/rasta.cpp:
//   blend<64>, draw_circle, line_aa (8x8, sixteenth-pixel geometry).
// KEHMRA 1930c98814d23299bdccf5d8e73a69babee9b294, src/kehmra.cpp:
//   k_flat, k_quad, k_cubic (0.125 physical pixel adaptive subdivision).
// New PocketOS glue is MIT under the repository LICENSE. The two pinned
// upstream trees contain no separate declared project license; this is a
// maintainer-authorized mathematical adaptation, not bundled upstream source
// libraries. No RASTA Display byte-buffer cast or RGBA screen allocation.
namespace pocketos { namespace render_quality {

constexpr int maximum_radius = 1024;
constexpr int maximum_line_length = 512;
inline bool ui_enabled(int width, int height) {
    // Constrained XS/S targets retain their exact integer primitives.
    return width >= 320 && height >= 320;
}

inline uint16_t blend64(uint16_t dst, uint16_t src, unsigned coverage) {
    const unsigned keep = 64 - coverage;
    const unsigned r = (((dst >> 11)&31) * keep + ((src >> 11)&31) * coverage + 32) >> 6;
    const unsigned g = (((dst >> 5)&63) * keep + ((src >> 5)&63) * coverage + 32) >> 6;
    const unsigned b = ((dst&31) * keep + (src&31) * coverage + 32) >> 6;
    return static_cast<uint16_t>((r<<11)|(g<<5)|b);
}
inline int near16(int coordinate) {
    const int d=coordinate*16;
    return d>8 ? d-8 : 0;
}
inline int far16(int coordinate) { return coordinate*16+8; }
inline int square(int x) { return x*x; }

// Exact grid disc sample count at a nonnegative pixel distance from its
// center. radius16 is bounded by 16*maximum_radius+8.
inline unsigned disk_samples(int dx, int dy, int radius16) {
    const int outer=square(radius16);
    if(square(near16(dx))+square(near16(dy))>outer) return 0;
    if(square(far16(dx))+square(far16(dy))<=outer) return 64;
    unsigned coverage=0;
    for(int sy=0;sy<8;++sy) {
        const int yy=square(dy*16+2*sy-7);
        for(int sx=0;sx<8;++sx)
            coverage += square(dx*16+2*sx-7)+yy<=outer;
    }
    return coverage;
}

// Same sample grid for an integer-width, round-capped line. The caller
// restricts visits to the four-pixel band along the dominant axis and
// bounds coordinate differences; 64-bit products cover the cross-square.
inline unsigned line_samples(int dx,int dy,int vx,int vy) {
    const int len=vx*vx+vy*vy;
    unsigned covered=0;
    for(int sy=0;sy<8;++sy) {
        const int py=dy*16+2*sy-7;
        for(int sx=0;sx<8;++sx) {
            const int px=dx*16+2*sx-7;
            const int dot=px*vx+py*vy;
            if(dot<=0 || !len) covered += square(px)+square(py)<=64;
            else if(dot>=16*len)
                covered += square(px-16*vx)+square(py-16*vy)<=64;
            else {
                const int64_t cross=int64_t(px)*vy-int64_t(py)*vx;
                covered += cross*cross<=int64_t(64)*len;
            }
        }
    }
    return covered;
}

// KEHMRA finite-chord flatness and De Casteljau subdivision. The
// icon coordinates are already physical pixels. Emit segment endpoints
// directly into a fixed-size mask, never an allocated path or edge list.
struct Point { float x,y; };
inline Point middle(Point a,Point b) {
    return {(a.x+b.x)*0.5f,(a.y+b.y)*0.5f};
}
inline bool flat(Point a,Point b,Point p) {
    constexpr float tolerance_squared=0.125f*0.125f;
    const float vx=b.x-a.x,vy=b.y-a.y,px=p.x-a.x,py=p.y-a.y;
    const float projection=px*vx+py*vy, length=vx*vx+vy*vy;
    if(projection<=0) return px*px+py*py<=tolerance_squared;
    if(projection>=length) {
        const float tx=p.x-b.x,ty=p.y-b.y;
        return tx*tx+ty*ty<=tolerance_squared;
    }
    const float cross=vx*py-vy*px;
    return cross*cross<=tolerance_squared*length;
}
constexpr unsigned max_curve_depth=10;
template<class Emit>
void quadratic(Point a,Point control,Point b,const Emit& emit,unsigned depth=0) {
    if(flat(a,b,control)||depth==max_curve_depth) { emit(a,b);return; }
    const Point ac=middle(a,control),cb=middle(control,b),mid=middle(ac,cb);
    quadratic(a,ac,mid,emit,depth+1);
    quadratic(mid,cb,b,emit,depth+1);
}
template<class Emit>
void cubic(Point a,Point c1,Point c2,Point b,const Emit& emit,unsigned depth=0) {
    if((flat(a,b,c1)&&flat(a,b,c2))||depth==max_curve_depth) { emit(a,b);return; }
    const Point ac=middle(a,c1),cc=middle(c1,c2),cb=middle(c2,b);
    const Point left=middle(ac,cc),right=middle(cc,cb),mid=middle(left,right);
    cubic(a,ac,left,mid,emit,depth+1);
    cubic(mid,right,cb,b,emit,depth+1);
}

} } // namespace pocketos::render_quality
