#pragma once
#include "rasta/include/display.h"
#include "engine_runtime.h"
#include <stddef.h>

// Non-owning native RGB565 pixel surface, clipped including stride/guards.
// RASTA speaks native RGB565; KEHMRA sees opaque straight RGBA8888 on the
// very same words. Neither adapter allocates a framebuffer.
namespace pocketos_graphics {
using native::Display;
class RGB565Display final : public Display {
public:
    RGB565Display(uint16_t* pixels,size_t capacity,int w,int h,int stride,bool rgba=false)
        : Display(w,h,rgba?PixelFormat::RGBA8888:PixelFormat::RGB565),
          data_(pixels), stride_(stride), rgba_(rgba),
          valid_(pixels&&w>0&&h>0&&stride>=w&&size_t(h)<=capacity/size_t(stride)) {}
    bool valid() const { return valid_; }
    void set_pixel(int x,int y,uint32_t c) override {
        if(inside(x,y))data_[size_t(y)*stride_+x]=native(c);
    }
    uint32_t get_pixel(int x,int y) const override {
        if(!inside(x,y))return 0;
        uint32_t p=data_[size_t(y)*stride_+x];
        if(!rgba_)return p;
        unsigned r=p>>11,g=(p>>5)&63,b=p&31;
        return ((r<<3|r>>2)<<24)|((g<<2|g>>4)<<16)|((b<<3|b>>2)<<8)|255;
    }
    // Upstream Display::pixels() describes packed big-endian bytes. This
    // adapter only supports virtual pixel/span operations, never wire bytes.
    const void* pixels() const override { return nullptr; }
    void fill_span(int x,int y,int w,uint32_t c) override {
        if(!valid_||y<0||y>=get_resolution_y()||w<=0)return;
        int64_t end=int64_t(x)+w;
        if(x<0)x=0;
        if(end>get_resolution_x())end=get_resolution_x();
        if(x<end)fill(data_+size_t(y)*stride_+x,size_t(end-x),native(c));
    }
private:
    // A span is mostly a long run of one colour, and a pixel per step made
    // the loop most of its cost: two pixels per store, eight per step. The
    // pair is copied in, not written through a uint32_t pointer, so this
    // holds with strict aliasing as well.
    static void fill(uint16_t* dst,size_t count,uint16_t color) {
        if(reinterpret_cast<uintptr_t>(dst)&3u){*dst++=color;--count;}
        const uint32_t pair=uint32_t(color)|(uint32_t(color)<<16);
        const auto store=[&](uint16_t* aligned){
#if defined(__GNUC__)
            aligned=static_cast<uint16_t*>(__builtin_assume_aligned(aligned,4));
#endif
            memcpy(aligned,&pair,sizeof pair);
        };
        uint16_t* const blocks_end=dst+(count&~size_t(7));
        for(;dst!=blocks_end;dst+=8){store(dst);store(dst+2);store(dst+4);store(dst+6);}
        uint16_t* const pairs_end=dst+(count&6);
        for(;dst!=pairs_end;dst+=2)store(dst);
        if(count&1)*dst=color;
    }
    bool inside(int x,int y) const {
        return valid_&&x>=0&&y>=0&&x<get_resolution_x()&&y<get_resolution_y();
    }
    uint16_t native(uint32_t c) const {
        return rgba_?uint16_t(((c>>16)&0xf800)|((c>>13)&0x07e0)|((c>>11)&0x1f)):uint16_t(c);
    }
    uint16_t* data_;int stride_;bool rgba_,valid_;
};
}
