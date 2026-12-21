#pragma once
#include "pocketos/resource.h"
#include "pocketos/render_quality.h"

// PocketOS Design Language: a 24-unit vector grid, consistent 1.7-unit
// round strokes. M/L/Q/C/Z are absolute SVG-style path commands.
// Native/freestanding mask raster with bounded KEHMRA-adapted curve flattening.
namespace pocketos_launcher_icons {
struct IconPath { const char* id; const char* path; };
inline constexpr IconPath paths[] = {
    {"LAUNCHER", "M4 4 L10 4 L10 10 L4 10 Z M14 4 L20 4 L20 10 L14 10 Z M4 14 L10 14 L10 20 L4 20 Z M14 14 L20 14 L20 20 L14 20 Z"},
    {"GROVEGUARD", "M12 21 L12 11 M12 14 C5 14 3 10 3 5 C9 5 12 8 12 14 M12 11 C12 5 16 3 21 3 C21 9 18 12 12 12 M7 21 L17 21"},
    {"SYSTEM", "M3 4 L21 4 L21 17 L3 17 Z M9 17 L9 21 M15 17 L15 21 M6 21 L18 21 M6 13 L9 10 L12 12 L17 7 L19 7"},
    {"CORE", "M5 5 L19 5 L19 19 L5 19 Z M9 9 L15 9 L15 15 L9 15 Z M8 2 L8 5 M16 2 L16 5 M8 19 L8 22 M16 19 L16 22 M2 8 L5 8 M2 16 L5 16 M19 8 L22 8 M19 16 L22 16"},
    {"VIDEO", "M3 5 Q3 4 5 4 L19 4 Q21 4 21 6 L21 18 Q21 20 19 20 L5 20 Q3 20 3 18 Z M10 8 L16 12 L10 16 Z"},
    {"INPUT", "M5 3 L20 14 L13 15 L17 21 L14 22 L10 16 L5 21 Z"},
    {"AUDIO", "M3 9 L7 9 L12 5 L12 19 L7 15 L3 15 Z M15 8 Q19 12 15 16 M18 5 Q24 12 18 19"},
    {"RIDDIM", "M3 4 L21 4 L21 20 L3 20 Z M9 4 L9 20 M15 4 L15 20 M3 9 L21 9 M3 15 L21 15 M5 6 L7 6 M11 12 L13 12 M17 17 L19 17"},
    {"STORAGE", "M3 6 C3 1 21 1 21 6 C21 11 3 11 3 6 Z M3 6 L3 18 C3 23 21 23 21 18 L21 6 M3 12 C3 17 21 17 21 12"},
    {"ALARM", "M12 5 C17 5 20 8 20 13 C20 18 17 21 12 21 C7 21 4 18 4 13 C4 8 7 5 12 5 Z M12 8 L12 13 L15 15 M3 6 L7 2 M17 2 L21 6 M6 20 L4 22 M18 20 L20 22"},
    {"TIME", "M12 3 C17 3 21 7 21 12 C21 17 17 21 12 21 C7 21 3 17 3 12 C3 7 7 3 12 3 Z M12 6 L12 12 L16 14"},
    {"LEVEL", "M3 7 Q3 5 5 5 L19 5 Q21 5 21 7 L21 17 Q21 19 19 19 L5 19 Q3 19 3 17 Z M7 10 L7 14 M17 10 L17 14 M12 9 C16 9 16 15 12 15 C8 15 8 9 12 9 Z"},
    {"GYROACCEL", "M12 3 L12 21 M3 12 L21 12 M9 6 L12 3 L15 6 M18 9 L21 12 L18 15 M9 18 L12 21 L15 18 M6 9 L3 12 L6 15 M9 9 L15 15"},
    {"ORIENTATION", "M7 3 L15 3 Q17 3 17 5 L17 13 Q17 15 15 15 L7 15 Q5 15 5 13 L5 5 Q5 3 7 3 Z M3 17 Q4 21 10 21 L20 21 M17 18 L20 21 L17 22"},
    {"POWER", "M4 7 L18 7 L18 17 L4 17 Z M18 10 L21 10 L21 14 L18 14 M11 8 L8 12 L13 12 L10 16"},
    {"AIR", "M3 8 Q12 1 21 8 M6 12 Q12 7 18 12 M9 16 Q12 13 15 16 M12 20 L12 20"},
    {"PERF", "M3 17 C3 5 21 5 21 17 M5 17 L19 17 M12 16 L17 10 M12 16 L12 16"},
    {"REGISTRY", "M4 4 L9 4 L9 9 L4 9 Z M15 4 L20 4 L20 9 L15 9 Z M9 16 L15 16 L15 21 L9 21 Z M6 9 L6 12 L18 12 L18 9 M12 12 L12 16"},
    {"LOG", "M5 3 L15 3 L19 7 L19 21 L5 21 Z M15 3 L15 7 L19 7 M8 11 L16 11 M8 15 L16 15 M8 18 L13 18"},
    {"APPMGR", "M3 4 L10 4 L10 11 L3 11 Z M14 4 L21 4 L21 11 L14 11 Z M3 15 L10 15 L10 22 L3 22 Z M14 18 L21 18 M17 15 L17 22"},
    {"THEME", "M12 3 C5 3 3 8 3 12 C3 18 7 21 12 21 C16 21 17 18 15 16 Q12 12 17 12 L19 12 Q22 12 21 9 C19 5 16 3 12 3 Z M7 9 L7 9 M11 6 L11 6 M16 7 L16 7 M7 15 L7 15"},
    {"ANIMATION", "M4 6 L12 6 L12 14 L4 14 Z M12 10 L20 10 L20 18 L12 18 Z M7 18 L7 21 L20 21 M15 3 L20 3 L20 7"},
    {"FOUNTAIN", "M12 21 L12 13 C12 5 5 4 3 10 M12 13 C12 5 19 4 21 10 M12 9 L12 3 M4 15 L4 16 M20 15 L20 16 M7 21 L17 21"},
    {"CONSOLE", "M3 5 L21 5 L21 19 L3 19 Z M6 9 L10 12 L6 15 M12 15 L18 15"},
    {"HELLO", "M5 5 L5 19 M5 12 L11 12 M11 5 L11 19 M17 5 L17 14 M17 18 L17 19"},
    {"RAM", "M3 7 L21 7 L21 17 L3 17 Z M6 10 L10 10 L10 14 L6 14 Z M14 10 L18 10 L18 14 L14 14 Z M6 17 L6 20 M10 17 L10 20 M14 17 L14 20 M18 17 L18 20"},
    {"FULLSCREEN", "M3 9 L3 3 L9 3 M15 3 L21 3 L21 9 M21 15 L21 21 L15 21 M9 21 L3 21 L3 15"},
    {"DOMOTICA", "M3 11 L12 3 L21 11 M5 10 L5 21 L19 21 L19 10 M10 21 L10 15 L14 15 L14 21"},
    {"APPSTORE", "M5 8 L19 8 L21 21 L3 21 Z M8 8 L8 6 C8 1 16 1 16 6 L16 8 M9 15 L15 15 M12 12 L12 18"},
    {"FLAPPY", "M3 13 C3 8 8 5 13 7 Q17 8 18 11 L22 13 L17 15 C15 21 7 21 4 17 Z M5 13 Q9 10 12 14 Q9 18 5 16 M15 10 L15 10"},
    {"POCKETCUBE", "M12 3 L21 8 L21 16 L12 21 L3 16 L3 8 Z M3 8 L12 13 L21 8 M12 13 L12 21"},
    {"FENIX", "M4 8 L14 3 L21 10 L19 18 L9 21 L3 15 Z M4 8 L12 12 L21 10 M12 12 L9 21 M5 10 L7 14 L9 12 L10 16"},
    {"TODO", "M5 5 L19 5 L19 21 L5 21 Z M9 3 L15 3 L15 7 L9 7 Z M8 11 L10 13 L13 10 M8 17 L10 19 L13 16 M15 12 L17 12 M15 18 L17 18"},
    {"EVENTTX", "M3 5 L21 5 L21 19 L3 19 Z M3 5 L12 12 L21 5 M12 15 L17 15 M15 13 L17 15 L15 17"},
    {"EVENTRX", "M3 5 L21 5 L21 19 L3 19 Z M3 5 L12 12 L21 5 M17 15 L12 15 M14 13 L12 15 L14 17"},
    {"SPECTACLE", "M12 2 L15 9 L22 12 L15 15 L12 22 L9 15 L2 12 L9 9 Z M4 3 L4 6 M2 4 L6 4 M20 18 L20 22 M18 20 L22 20"},
};
inline const char* find(const char* id) {
    if (!id) return nullptr;
    for (const auto& entry : paths) {
        const char* a = id;
        const char* b = entry.id;
        while (*a && *a == *b) { ++a; ++b; }
        if (!*a && !*b) return entry.path;
    }
    return nullptr;
}
inline constexpr int min_size = 24;
#if defined(POCKETOS_NATIVE_TOUCH_UI)
// Android has room for native-density vector masks; embedded RAM is unchanged.
inline constexpr int max_size = 320;
#else
inline constexpr int max_size = 120;
#endif
inline constexpr int capacity = (max_size * max_size + 1) / 2;

using Point=pocketos::render_quality::Point;
inline Point lerp(Point a, Point b, float t) {
    return {a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t};
}
inline float distance2(Point p, Point a, Point b) {
    const float dx=b.x-a.x, dy=b.y-a.y;
    const float len=dx*dx+dy*dy;
    float t=len>0 ? ((p.x-a.x)*dx+(p.y-a.y)*dy)/len : 0;
    if (t<0) t=0;
    if (t>1) t=1;
    const float x=p.x-a.x-t*dx, y=p.y-a.y-t*dy;
    return x*x+y*y;
}
inline int number(const char*& p) {
    while (*p==' ') ++p;
    int n=0;
    while (*p>='0' && *p<='9') { n=n*10+(*p-'0'); ++p; }
    return n;
}
inline Point point(const char*& p, float scale) {
    const int x=number(p), y=number(p);
    return {x*scale,y*scale};
}

// Each nibble first stores a 2x2 subpixel bitmask. Segment coverage is
// unioned, then converted to ordinary 4bpp alpha. No heap or libm.
class Raster {
public:
    uint8_t pixels[capacity] = {};
    bool render(const char* id, int size, bool* reused=nullptr) {
        if (reused) *reused=false;
        const char* p=find(id);
        if (!p || size<min_size || size>max_size) return false;
        // The source is an immutable catalogue entry; pointer and physical
        // size are a complete key. Color is applied when drawing the mask.
        if (p==cached_path_ && size==size_) {
            if (reused) *reused=true;
            return true;
        }
        cached_path_=nullptr;
        size_=size;
        const int bytes=(size*size+1)/2;
        for (int i=0;i<bytes;++i) pixels[i]=0;
        const float scale=size/24.0f;
        radius_=0.85f*scale;
        Point current{}, start{};
        while (*p) {
            if (*p==' ') { ++p; continue; }
            const char command=*p++;
            if (command=='M') { current=point(p,scale); start=current; }
            else if (command=='L') {
                const Point end=point(p,scale);
                stroke(current,end); current=end;
            } else if (command=='Z') { stroke(current,start); current=start; }
            else if (command=='Q' || command=='C') {
                const Point a=point(p,scale);
                const Point b=point(p,scale);
                const Point end=command=='C' ? point(p,scale) : b;
                if(size>=48) {
                    // The pinned KEHMRA flatness rule requests only as many
                    // segments as physical curvature needs (subpixel error).
                    const auto emit=[this](Point p0,Point p1){stroke(p0,p1);};
                    if(command=='C')pocketos::render_quality::cubic(current,a,b,end,emit);
                    else pocketos::render_quality::quadratic(current,a,end,emit);
                } else {
                    // Keep the accepted compact-display raster byte-for-byte.
                    Point previous=current;
                    for (int i=1;i<=16;++i) {
                        const float t=i/16.0f;
                        const Point ab=lerp(current,a,t), bc=lerp(a,b,t);
                        Point q=lerp(ab,bc,t);
                        if (command=='C') q=lerp(q,lerp(bc,lerp(b,end,t),t),t);
                        stroke(previous,q); previous=q;
                    }
                }
                current=end;
            } else return false;
        }
        constexpr uint8_t coverage[16]={0,4,4,8,4,8,8,11,4,8,8,11,8,11,11,15};
        for (int i=0;i<bytes;++i)
            pixels[i]=static_cast<uint8_t>((coverage[pixels[i]>>4]<<4)|coverage[pixels[i]&15]);
        cached_path_=pocketos_launcher_icons::find(id);
        return true;
    }
private:
    const char* cached_path_=nullptr;
    int size_=0;
    float radius_=0;
    void stroke(Point a, Point b) {
        int x0=static_cast<int>((a.x<b.x?a.x:b.x)-radius_-1);
        int y0=static_cast<int>((a.y<b.y?a.y:b.y)-radius_-1);
        int x1=static_cast<int>((a.x>b.x?a.x:b.x)+radius_+1);
        int y1=static_cast<int>((a.y>b.y?a.y:b.y)+radius_+1);
        if (x0<0) x0=0;
        if (y0<0) y0=0;
        if (x1>=size_) x1=size_-1;
        if (y1>=size_) y1=size_-1;
        const float rr=radius_*radius_;
        const float inner=radius_>0.36f?radius_-0.36f:0;
        const float outer=radius_+0.36f;
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            const int index=y*size_+x;
            const int shift=(index&1)?0:4;
            uint8_t& packed=pixels[index/2];
            if (((packed>>shift)&15)==15) continue;
            const float d=distance2({x+0.5f,y+0.5f},a,b);
            if (d>=outer*outer) continue;
            unsigned bits=0;
            if (d<=inner*inner) bits=15;
            else for (int sy=0;sy<2;++sy) for (int sx=0;sx<2;++sx)
                if (distance2({x+0.25f+0.5f*sx,y+0.25f+0.5f*sy},a,b)<=rr)
                    bits|=1u<<(sy*2+sx);
            packed=static_cast<uint8_t>(packed|(bits<<shift));
        }
    }
};
} // namespace pocketos_launcher_icons
