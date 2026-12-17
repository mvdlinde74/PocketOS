#include "frame_delta.h"
#include "pocket_os_settings.h"
#include "apps/launcher/layout.h"
#include "apps/launcher/vector_icons.h"
#include <cassert>
#include <vector>

using namespace waveshare18;
static void check(Rect r,unsigned x,unsigned y,unsigned w,unsigned h){
    assert(r.x==x&&r.y==y&&r.w==w&&r.h==h);
}
int main(){
    std::vector<uint8_t> a(bytes),b(bytes);
    for(const int r:{0,90,180,270}){
        const unsigned w=width(r),h=height(r);
        check(frame_delta(a.data(),b.data(),r),0,0,0,0);
        const size_t last=bytes-2;
        a[last]=1;
        auto dirty=frame_delta(a.data(),b.data(),r);
        check(dirty,w-1,h-1,1,1);
        remember_frame(b.data(),a.data(),dirty,r);
        check(frame_delta(a.data(),b.data(),r),0,0,0,0);
        a[1]=7;
        a[last]=0;
        dirty=frame_delta(a.data(),b.data(),r);
        check(dirty,0,0,w,h);
        remember_frame(b.data(),a.data(),dirty,r);
        assert(a==b);
        a[1]=0;
        remember_frame(b.data(),a.data(),{0,0,1,1},r);
        assert(a==b);
        // A nontrivial partial update spanning unequal rows.
        a[(size_t(5)*w+3)*2]=42;
        a[(size_t(8)*w+11)*2+1]=42;
        dirty=frame_delta(a.data(),b.data(),r);
        check(dirty,3,5,9,4);
        remember_frame(b.data(),a.data(),dirty,r);
        assert(a==b);
        a.assign(bytes,0);b.assign(bytes,0);
        pocketos_launcher::Layout layout(int(w),int(h),15);
        assert(layout.valid()&&layout.page_size<=POCKETOS_LAUNCHER_ICON_CACHE_SLOTS);
        const char* names[]={"CORE","VIDEO","INPUT","STORAGE","LOG","APPMGR","THEME","ANIMATION","FOUNTAIN"};
        static pocketos_launcher_icons::Raster cache[POCKETOS_LAUNCHER_ICON_CACHE_SLOTS];
        for(int repeat=0;repeat<2;++repeat)
            for(int i=0;i<layout.page_size;++i){
                bool reused=false;
                assert(cache[i].render(names[i],layout.icon,&reused));
                if(repeat==1)assert(reused);
            }
    }
}
