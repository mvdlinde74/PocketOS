#include <jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdio>
#include <sys/statvfs.h>
#include "storage.h"
#include <chrono>
#include <ctime>
#include "ui_size.h"
#include <memory>
#include <new>
#include "pocketos/pocket_os.h"
#include "native_window.h"
#include "touch.h"

namespace {
constexpr const char* TAG="PocketOSNative";
using Clock=std::chrono::steady_clock;
struct Host {
    ANativeWindow* window;
    const int W,H;
    std::vector<uint16_t> core,scanout;
    std::string files;
    std::unique_ptr<PocketOS> os;
    JNIEnv* env=nullptr; // All Core calls and destruction run on the Activity UI thread.
    jobject activity=nullptr;
    jmethodID play_tone=nullptr;
    int volume=70;
    Clock::time_point epoch=Clock::now();
    pocketos_android::TouchPoint contact{};
    int orientation=90;
    bool touching=false, dirty=true, first=true;
    Host(ANativeWindow* w,int width,int height,const char* dir):window(w),W(width),H(height),core(size_t(width)*height),scanout(size_t(width)*height),files(dir){}
    ~Host(){os.reset();if(activity&&env)env->DeleteGlobalRef(activity);ANativeWindow_release(window);}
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
    state->video_ready=state->touch_ready=state->serial_ready=state->storage_ready=true;
    state->audio_ready=h.activity&&h.play_tone;
    const std::time_t now=std::time(nullptr);
    std::tm local{};
    state->rtc_ready=now!=static_cast<std::time_t>(-1)&&localtime_r(&now,&local)!=nullptr;
    if(state->rtc_ready){
        state->rtc_year=local.tm_year+1900;state->rtc_month=local.tm_mon+1;state->rtc_day=local.tm_mday;
        state->rtc_hour=state->rtc_alarm_hour=local.tm_hour;
        state->rtc_minute=state->rtc_alarm_minute=local.tm_min;
        state->rtc_second=state->rtc_alarm_second=local.tm_sec;
    }
    struct statvfs space{};
    if(statvfs(h.files.c_str(),&space)==0)state->storage_mb=static_cast<uint32_t>(std::min<uint64_t>(UINT32_MAX,uint64_t(space.f_bavail)*space.f_frsize/1048576));
    const int W=h.W,H=h.H;
    state->touching=h.touching;
    int x=h.contact.x,y=h.contact.y;
    if(h.orientation==0){x=h.contact.y;y=W-1-h.contact.x;}
    if(h.orientation==180){x=H-1-h.contact.y;y=h.contact.x;}
    if(h.orientation==270){x=W-1-h.contact.x;y=H-1-h.contact.y;}
    state->touch_x=static_cast<uint16_t>(x);state->touch_y=static_cast<uint16_t>(y);
}
bool init(void* p,PocketOSPlatformState* s){if(!s)return false;update(p,s);return true;}
uint16_t* framebuffer(void* p,size_t* n){if(n)*n=host(p).core.size();return host(p).core.data();}
void orientation(void* p,int d){
    auto& h=host(p);
    if(d==0||d==90||d==180||d==270){
        if(h.orientation!=d){h.touching=false;std::fill(h.scanout.begin(),h.scanout.end(),0);h.dirty=true;}
        h.orientation=d;
    }
}
void blit(void* p,int x,int y,int w,int h,const uint16_t* src,int stride){
    auto& t=host(p);
    const int W=t.W,H=t.H;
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
bool read_file(void* p,const char* path,void* out,size_t cap,size_t* n){
    return pocketos_android::read_file(host(p).files,path,out,cap,n);
}
bool write_file(void* p,const char* path,const void* data,size_t n){
    return pocketos_android::write_file(host(p).files,path,data,n);
}
void audio_volume(void* p,int v){host(p).volume=std::clamp(v,0,100);}
void audio_tone(void* p,int hz,int ms){
    auto& h=host(p);
    if(!h.activity||!h.play_tone||!h.env)return;
    if(!h.env->CallBooleanMethod(h.activity,h.play_tone,hz,ms,h.volume))
        log_line(nullptr,"AUDIO TONE FAILED");
    if(h.env->ExceptionCheck()){h.env->ExceptionClear();log_line(nullptr,"AUDIO JNI FAILED");}
}
PocketOSPlatform platform(Host& h){
    PocketOSPlatform p{};
    p.user=&h;p.video_width=h.W;p.video_height=h.H;p.video_format=PocketOSPixelFormat::RGB565;
    p.button_count=0;p.init=init;p.update=update;p.millis=millis;p.micros=micros;
    p.video_framebuffer=framebuffer;p.video_blit_rgb565=blit;p.video_orientation=orientation;
    p.console_write=log_line;p.serial_write=log_line;
    p.storage_read=read_file;p.storage_write=write_file;
    p.audio_tone=audio_tone;p.audio_volume=audio_volume;
    return p;
}
Host* from(jlong p){return reinterpret_cast<Host*>(static_cast<intptr_t>(p));}
}
extern "C" JNIEXPORT jlong JNICALL Java_org_pocketos_nativeapp_MainActivity_create(JNIEnv* env,jobject activity,jobject surface,jint width,jint height,jstring files){
    if(width<=0||height<=0||width>8192||height>8192||uint64_t(width)*height>20000000||!files)return 0;
    const char* dir=env->GetStringUTFChars(files,nullptr);
    if(!dir)return 0;
    ANativeWindow* w=ANativeWindow_fromSurface(env,surface);
    if(!w){env->ReleaseStringUTFChars(files,dir);return 0;}
    std::unique_ptr<Host> h;
    const auto ui=pocketos_android::ui_size(width,height);
    try {h.reset(new Host(w,ui.width,ui.height,dir));} catch (...) {ANativeWindow_release(w);}
    env->ReleaseStringUTFChars(files,dir);
    if(!h)return 0;
    h->env=env;
    h->activity=env->NewGlobalRef(activity);
    jclass cls=env->GetObjectClass(activity);
    if(cls){h->play_tone=env->GetMethodID(cls,"playTone","(III)Z");env->DeleteLocalRef(cls);}
    if(env->ExceptionCheck())env->ExceptionClear();
    if(!h->activity||!h->play_tone){log_line(nullptr,"AUDIO BRIDGE INIT FAIL");return 0;}
    __android_log_print(ANDROID_LOG_INFO,TAG,"LOGICAL FRAMEBUFFER %d x %d RGB565; VIEW %d x %d",ui.width,ui.height,width,height);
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
    if(h->dirty&&pocketos_android::present(h->window,h->scanout.data(),h->W,h->H,h->W)){
        h->dirty=false;
        if(h->first){h->first=false;log_line(nullptr,"FIRST RGB565 FRAME PASS");}
    }
}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_touch(JNIEnv*,jclass,jlong handle,jfloat x,jfloat y,jint width,jint height,jboolean down){
    auto* h=from(handle);if(!h)return;
    h->touching=down&&pocketos_android::map_touch(x,y,width,height,h->W,h->H,h->contact);
}
extern "C" JNIEXPORT void JNICALL Java_org_pocketos_nativeapp_MainActivity_redraw(JNIEnv*,jclass,jlong handle){if(auto* h=from(handle))h->dirty=true;}
