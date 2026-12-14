#include "pocketos/internal.h"
#include <cstdio>
#include <cstring>
#include <vector>
namespace {
constexpr int W=1280,H=720;
struct Harness {
    std::vector<uint16_t> fb=std::vector<uint16_t>(size_t(W)*H);
    uint32_t ms=0;
    unsigned frames=0;
    bool valid=true;
};
Harness& h(void* p){return *static_cast<Harness*>(p);}
bool init(void*,PocketOSPlatformState* s){s->video_ready=s->touch_ready=s->serial_ready=true;return true;}
uint16_t* fb(void* p,size_t* n){*n=h(p).fb.size();return h(p).fb.data();}
void blit(void* p,int x,int y,int w,int height,const uint16_t* src,int stride){
    auto& a=h(p);
    a.valid&=x>=0&&y>=0&&w>0&&height>0&&x+w<=W&&y+height<=H&&stride==W&&src==a.fb.data()+y*W+x;
    ++a.frames;
}
void tick(PocketOS& os,Harness& a,int count){for(int i=0;i<count;++i){a.ms+=20;os.loop();}}
}
int main(){
    Harness a;PocketOSPlatform p{};
    p.user=&a;p.video_width=W;p.video_height=H;p.button_count=0;p.init=init;
    p.millis=[](void* u){return h(u).ms;};
    p.micros=[](void* u){return h(u).ms*1000u;};
    p.video_framebuffer=fb;p.video_blit_rgb565=blit;
    PocketOS os(p);if(!os.init())return 1;
    tick(os,a,240);
    auto* s=pocketos::S(&os);
    if(s->boot_active||s->app_count!=12||std::strcmp(s->apps[s->current_app].id,"LAUNCHER")||!a.valid||!a.frames)return 2;
    const auto first=a.fb;
    for(size_t i=1;i<s->app_count;++i){
        if(!pocketos::shell_launch_app(os,s->apps[i].id))return 3;
        tick(os,a,15);
        if(s->current_app!=static_cast<int>(i)||!a.valid)return 4;
        std::printf("TAB5 APP PASS | %s\n",s->apps[i].id);
    }
    if(!pocketos::shell_launch_app(os,"LAUNCHER"))return 5;
    tick(os,a,15);
    PocketOSEvent e{};e.type=PocketOSEventType::SwipeLeft;
    pocketos::dispatch_shell_event(os,e);tick(os,a,2);
    if(s->current_app!=0||a.fb==first)return 6;
    e.type=PocketOSEventType::SwipeRight;pocketos::dispatch_shell_event(os,e);tick(os,a,2);
    if(s->current_app!=0)return 7;
    // At 1280x720 the first tile is centered near x=421.
    e.type=PocketOSEventType::Tap;e.x=421;e.y=140;
    pocketos::dispatch_shell_event(os,e);tick(os,a,15);
    if(std::strcmp(s->apps[s->current_app].id,"CORE"))return 8;
    e.type=PocketOSEventType::SwipeUp;pocketos::dispatch_shell_event(os,e);tick(os,a,15);
    if(s->current_app!=0||!a.valid)return 9;
    std::printf("TAB5 | 12 apps | %u frames | lifecycle / touch / RGB565 regions PASS\n",a.frames);
}
