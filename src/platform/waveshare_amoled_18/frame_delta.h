#pragma once
#include "amoled_geometry.h"

namespace waveshare18 {
// Compare exact wire pixels, not a hash. Conservative bounding rect includes
// every changed pixel, even if a Core dirty hint was broader or incomplete.
inline Rect frame_delta(const uint8_t* current,const uint8_t* previous,int rotation) {
    const unsigned w=width(rotation),h=height(rotation);
    Rect result{};
    for(unsigned y=0;y<h;++y){
        const auto* a=current+size_t(y)*w*2;
        const auto* b=previous+size_t(y)*w*2;
        if(memcmp(a,b,size_t(w)*2)==0)continue;
        unsigned left=0,right=w;
        while(a[2*left]==b[2*left]&&a[2*left+1]==b[2*left+1])++left;
        while(right>left+1&&a[2*(right-1)]==b[2*(right-1)]&&
              a[2*(right-1)+1]==b[2*(right-1)+1])--right;
        result=merge(result,{uint16_t(left),uint16_t(y),uint16_t(right-left),1});
    }
    return result;
}
// Update only after the hardware accepted the present. The alignment padding
// in the physical panel window is necessarily identical outside this rect.
inline void remember_frame(uint8_t* previous,const uint8_t* current,Rect dirty,int rotation) {
    const unsigned w=width(rotation);
    if(!valid_rect(dirty,w,height(rotation)))return;
    if(dirty.x==0&&dirty.w==w){
        const size_t start=size_t(dirty.y)*w*2;
        memcpy(previous+start,current+start,size_t(dirty.h)*w*2);
    }else{
        for(unsigned y=dirty.y;y<unsigned(dirty.y)+dirty.h;++y){
            const size_t start=(size_t(y)*w+dirty.x)*2;
            memcpy(previous+start,current+start,size_t(dirty.w)*2);
        }
    }
}
}
