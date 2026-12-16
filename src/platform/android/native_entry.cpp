#include <jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <memory>
#include <new>
#include "pocketos/pocket_os.h"
#include "native_window.h"
#include "touch.h"

namespace {
constexpr int W=1280,H=720;
constexpr const char* TAG="PocketOSNative";
using Clock=std::chrono::steady_clock;
struct Host {
    ANativeWindow* window;
    std::array<uint16_t,W*H> core{},scanout{};
    std::unique_ptr<PocketOS> os;
    Clock::time_point epoch=Clock::now();
    pocketos_android::TouchPoint contact{};
    int orientation=90;
    bool touching=false, dirty=true, first=true;
    explicit Host(ANativeWindow* w):window(w){}
    ~Host(){os.reset();ANativeWindow_release(window);}
};
Host& host(void* p){return *static_cast<Host*>(p);}
void log_line(void*,const char* s){if(s)__android_log_write(ANDROID_LOG_INFO,TAG,s);}
uint32_t micros(void* p){
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-host(p).epoch).count());
}
uint32_t millis(void* p){
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-host(p).epoch).count());
}
void update(void* p,PocketOSPlatformState* state){
    auto& h=host(p);
    state->video_ready=state->touch_ready=state->serial_ready=true;
    state->touching=h.touching;
    int x=h.contact.x,y=h.contact.y;
    if(h.orientation==0){x=h.contact.y;y=W-1-h.contact.x;}
    if(h.orientation==180){x=H-1-h.contact.y;y=h.contact.x;}
    if(h.orientation==270){x=W-1-h.contact.x;y=H-1-h.contact.y;}
    state->touch_x=static_cast<uint16_t>(x);state->touch_y=static_cast<uint16_t>(y);
}
bool init(void* p,PocketOSPlatformState* s){if(!s)return false;update(p,s);return true;}
uint16_t* framebuffer(void* p,size_t* n){if(n)*n=W*H;return host(p).core.data();}
void orientation(void* p,int d){
    auto& h=host(p);
    if(d==0||d==90||d==180||d==270){
        if(h.orientation!=d){h.touching=false;h.scanout.fill(0);h.dirty=true;}
        h.orientation=d;
    }
}
void blit(void* p,int x,int y,int w,int h,const uint16_t* src,int stride){
    auto& t=host(p);
    const int lw=t.orientation%180?W:H,lh=t.orientation%180?H:W;
    if(!src||x<0||y<0||w<=0||h<=0||stride<w||x>=lw||y>=lh||w>lw-x||h>lh-y)return;
    for(int j=0;j<h;++j){
        if(t.orientation==90){
            std::copy_n(src+j*stride,w,t.scanout.data()+(y+j)*W+x);
        }else for(int i=0;i<w;++i){
            const int px=x+i,py=y+j;
            int dx=px,dy=py;
            if(t.orientation==0){dx=W-1-py;dy=px;}
            if(t.orientation==180){dx=py;dy=H-1-px;}
            if(t.orientation==270){dx=W-1-px;dy=H-1-py;}
            t.scanout[dy*W+dx]=src[j*stride+i];
        }
    }
    t.dirty=true;
}
PocketOSPlatform platform(Host& h){
    PocketOSPlatform p{};
    p.user=&h;p.video_width=W;p.video_height=H;p.video_format=PocketOSPixelFormat::RGB565;
    p.button_count=0;p.init=init;p.update=update;p.millis=millis;p.micros=micros;
    p.video_framebuffer=framebuffer;p.video_blit_rgb565=blit;p.video_orientation=orientation;
    p.console_write=log_line;p.serial_write=log_line;
    return p;
}
Host* from(jlong p){return reinterpret_cast<Host*>(static_cast<intptr_t>(p));}
}
extern "C" JNIEXPORT jlong JNICALL Java_org_pocketos_nativeapp_MainActivity_create(JNIEnv* env,jclass,jobject surface){
    ANativeWindow* w=ANativeWindow_fromSurface(env,surface);
    if(!w)return 0;
    std::unique_ptr<Host> h(new(std::nothrow) Host(w));
    if(!h){ANativeWindow_release(w);return 0;}
    h->os.reset(new(std::nothrow) PocketOS(platform(*h)));
    if(!h->os||!h->os->init()){
        log_line(nullptr,"CORE INIT FAIL");return 0;
    }
    log_line(nullptr,"CORE INIT PASS");
    return static_cast<jlong>(reinterpret_cast<intptr_t>(h.release()));
}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_destroy(JNIEnv*,jclass,jlong handle){delete from(handle);}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_frame(JNIEnv*,jclass,jlong handle){
    auto* h=from(handle);if(!h)return;
    h->os->loop();
    if(h->dirty&&pocketos_android::present(h->window,h->scanout.data(),W,H,W)){
        h->dirty=false;
        if(h->first){h->first=false;log_line(nullptr,"FIRST RGB565 FRAME PASS");}
    }
}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_touch(JNIEnv*,jclass,jlong handle,jfloat x,jfloat y,jint width,jint height,jboolean down){
    auto* h=from(handle);if(!h)return;
    h->touching=down&&pocketos_android::map_touch(x,y,width,height,W,H,h->contact);
}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_redraw(JNIEnv*,jclass,jlong handle){if(auto* h=from(handle))h->dirty=true;}
