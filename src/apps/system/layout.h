#pragma once
#include "pocketos/display_profile.h"

namespace pocketos_system {
struct Rect {
    int x,y,w,h;
    bool contains(int px,int py)const{return w>0&&h>0&&px>=x&&py>=y&&px<x+w&&py<y+h;}
};
struct Layout {
    pocketos::DisplayTokens tokens;
    Rect header,body,previous,details,next;
    explicit Layout(int w,int h):tokens(pocketos::display_tokens(w,h)) {
        const int gap=tokens.gap,top=tokens.titlebar+gap;
        const int footer=h-tokens.normal_font-3*gap;
        const int width=w-2*gap,third=(width-2*gap)/3;
        header={gap,top,width,tokens.large_font+gap};
        body={gap,top+header.h,width,footer-top-header.h-gap};
        previous={gap,footer,third,h-footer-gap};
        details={2*gap+third,footer,third,h-footer-gap};
        next={3*gap+2*third,footer,width-2*third-2*gap,h-footer-gap};
    }
};
}
