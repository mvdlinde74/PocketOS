#pragma once
#include <stdint.h>

// Shared bounded RASTA coverage kernel. The PocketOS UI keeps its explicit
// integer boundary policy and fast spans; RASTA retains its original FP tie.
namespace pocketos_graphics { namespace native { namespace raster {
constexpr int maximum_radius = 1024;
constexpr int maximum_line_length = 512;
template<unsigned Range=64>
inline uint32_t mix(uint32_t dst,uint32_t src,unsigned coverage) {
    return (dst*(Range-coverage)+src*coverage+Range/2)/Range;
}
template<unsigned Range=64>
inline uint16_t blend565(uint16_t dst,uint16_t src,unsigned coverage) {
    return uint16_t((mix<Range>((dst>>11)&31,(src>>11)&31,coverage)<<11) |
                    (mix<Range>((dst>>5)&63,(src>>5)&63,coverage)<<5) |
                    mix<Range>(dst&31,src&31,coverage));
}
inline int32_t square(int32_t x) { return x*x; }
inline int32_t near16(int32_t coordinate) {
    const int32_t d=coordinate*16;
    return d>8?d-8:0;
}
inline int32_t far16(int32_t coordinate) {return coordinate*16+8;}

// Nonnegative pixel distances; both radii are in sixteenth-pixel units.
// Callers limit the radius/coordinates to the bounded kernel's range.
inline unsigned annulus_samples(int32_t dx,int32_t dy,int32_t outer16,int32_t inner16=0) {
    const int32_t outer=square(outer16),inner=square(inner16);
    const int32_t nearest=square(near16(dx))+square(near16(dy));
    const int32_t farthest=square(far16(dx))+square(far16(dy));
    if(nearest>outer||farthest<inner)return 0;
    if(nearest>=inner&&farthest<=outer)return 64;
    unsigned coverage=0;
    for(int sy=0;sy<8;++sy) {
        const int32_t yy=square(dy*16+2*sy-7);
        for(int sx=0;sx<8;++sx) {
            const int32_t d=square(dx*16+2*sx-7)+yy;
            coverage+=d>=inner&&d<=outer;
        }
    }
    return coverage;
}
inline unsigned disk_samples(int32_t dx,int32_t dy,int32_t radius16) {
    return annulus_samples(dx,dy,radius16);
}

// Scan the shrinking circle quadrant; full interior spans are emitted once
// and only boundary pixels use 8x8 subsampling. Target clips its output.
template<class Target>
void cap_rows(const Target& out,int64_t left,int64_t right,int64_t top,int64_t bottom,
              int radius,int32_t radius16,int first_dy,uint16_t color) {
    const int32_t limit=square(radius16);
    int outer=radius,full=radius;
    for(int dy=first_dy;dy<=radius;++dy) {
        const int32_t near_y=square(near16(dy)),far_y=square(far16(dy));
        while(outer>=0&&square(near16(outer))+near_y>limit)--outer;
        while(full>=0&&square(far16(full))+far_y>limit)--full;
        const int64_t yt=top-dy,yb=bottom+dy;
        if(!out.row_visible(yt)&&!out.row_visible(yb))continue;
        if(full>=0||left<right) {
            const int64_t a=full>=0?left-full:left+1;
            const int64_t b=full>=0?right+full:right-1;
            out.span(a,b,yt,color);
            if(yb!=yt)out.span(a,b,yb,color);
        }
        for(int dx=full+1;dx<=outer;++dx) {
            const unsigned count=disk_samples(dx,dy,radius16);
            out.blend(left-dx,yt,color,count);
            if(left!=right||dx!=0)out.blend(right+dx,yt,color,count);
            if(yb!=yt) {
                out.blend(left-dx,yb,color,count);
                if(left!=right||dx!=0)out.blend(right+dx,yb,color,count);
            }
        }
    }
}

// Short round-capped line, sampled on the original RASTA 8x8 grid.
// The optional upstream tie rule preserves stand-alone RASTA's reference
// floating-point equality behavior. PocketGUI uses exact integer coverage.
template<bool ReferenceTie=false>
inline unsigned line_samples(int32_t dx,int32_t dy,int32_t vx,int32_t vy) {
    const int32_t len=vx*vx+vy*vy;
    unsigned covered=0;
    for(int sy=0;sy<8;++sy) {
        const int32_t py=dy*16+2*sy-7;
        for(int sx=0;sx<8;++sx) {
            const int32_t px=dx*16+2*sx-7;
            const int32_t dot=px*vx+py*vy;
            if(dot<=0||!len)covered+=square(px)+square(py)<=64;
            else if(dot>=16*len)
                covered+=square(px-16*vx)+square(py-16*vy)<=64;
            else {
                const int64_t cross=int64_t(px)*vy-int64_t(py)*vx;
                const int64_t lhs=cross*cross,rhs=int64_t(64)*len;
                if(lhs<rhs)++covered;
                else if(lhs==rhs) {
                    if(ReferenceTie) {
                        const double fx=px/16.0,fy=py/16.0;
                        const double t=(fx*vx+fy*vy)/len;
                        const double ex=fx-t*vx,ey=fy-t*vy;
                        covered+=ex*ex+ey*ey<=0.25;
                    } else ++covered;
                }
            }
        }
    }
    return covered;
}
} } }
