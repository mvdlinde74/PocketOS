// Native V1: ATUM loads real RAITH. Core owns all drawing and SILK gestures.
#include <Arduino.h>
#include <Wire.h>
#include <SD_MMC.h>
#include <new>
#include <cstring>
#include <cstdio>
#include "waveshare_raith.h"
#include "frame_delta.h"
#include "pocketos/pocket_os.h"

// Do not include contract File in the Arduino FS translation unit.
const Resource* waveshare_sd_resource(void*,uint32_t);
uint8_t waveshare_sd_open(void*,const char*,uint8_t,void*&);

using namespace waveshare18;
namespace {
Board panel;
Runtime runtime;
PocketOS* os=nullptr;
bool display_ready=false,sd_ready=false,pending=false,scanout_error=false;
uint32_t sd_mb=0;
int rotation=0;
Rect damage{};
bool force_full=true;
uint8_t* previous_wire=nullptr;
uint32_t core_started=0,core_finished=0;
struct Performance {
    uint32_t epoch=0,frames=0;
    uint64_t core=0,wire=0,copy=0,spi=0,total_bytes=0,stripes=0,delta=0;
    uint32_t panel_frames=0;
} perf;
void print(void*,const char* text){
    // Native USB is optional. Never wait for a host or an absent monitor.
    if(!text||!Serial)return;
    const auto len=std::strlen(text);
    if(len>256||Serial.availableForWrite()<int(len+2))return;
    Serial.write(reinterpret_cast<const uint8_t*>(text),len);
    Serial.write(reinterpret_cast<const uint8_t*>("\r\n"),2);
}
void update(void*,PocketOSPlatformState* s){
    s->video_ready=display_ready;s->touch_ready=panel.touch_ready();
    s->serial_ready=bool(Serial);s->storage_ready=sd_ready;s->storage_mb=sd_mb;
    s->audio_ready=false;
    // Throttle controller reads, but preserve last contact between poll ticks.
    static uint32_t previous=0;
    static Point raw{};
    static bool contact=false;
    const uint32_t now=::millis();
    if(now-previous>=10){previous=now;contact=panel.touch(raw);}
    const auto p=logical(raw.x,raw.y,rotation);
    s->touching=contact;s->touch_x=p.x;s->touch_y=p.y;
    while(Serial.available()&&s->console_text_length<sizeof(s->console_text)-1){
        const int c=Serial.read();
        if(c=='\r')continue;
        if(c=='\n'){++s->console_submit_count;break;}
        if(c==8||c==127){++s->console_backspace_count;break;}
        if(c>=32&&c<127)s->console_text[s->console_text_length++]=char(c);
    }
    s->console_text[s->console_text_length]=0;
}
bool init(void* user,PocketOSPlatformState* s){update(user,s);return display_ready;}
uint32_t ms(void*){return ::millis();}
uint32_t us(void*){return ::micros();}
void sleep_ms(void*,uint32_t n){delay(n);}
uint16_t* fb(void*,size_t* n){if(n)*n=runtime.artwork?pixels:0;return runtime.artwork;}
void rotate(void*,int r){
    if(valid_rotation(r)&&rotation!=r){rotation=r;force_full=true;}
}
void brightness(void*,int percent){panel.brightness(percent<0?0:unsigned(percent));}
void blit(void*,int x,int y,int w,int h,const uint16_t* src,int stride){
    const int lw=width(rotation),lh=height(rotation);
    if(x<0||y<0||w<=0||h<=0||x>=lw||y>=lh||w>lw-x||h>lh-y||
       stride!=lw||src!=runtime.artwork+size_t(y)*lw+x){
        scanout_error=true;return;
    }
    damage=merge(damage,{uint16_t(x),uint16_t(y),uint16_t(w),uint16_t(h)});
    pending=true;
}
void restart(void*){ESP.restart();}
PocketOSPlatform platform(){
    PocketOSPlatform p{};
    p.video_width=W;p.video_height=H;p.video_format=PocketOSPixelFormat::RGB565;p.button_count=0;
    p.init=init;p.update=update;p.millis=ms;p.micros=us;p.delay_ms=sleep_ms;
    p.video_framebuffer=fb;p.video_blit_rgb565=blit;
    p.video_orientation=rotate;p.video_brightness=brightness;
    p.console_write=print;p.serial_write=print;p.restart=restart;
    if(sd_ready){p.resource_retrieve=waveshare_sd_resource;p.storage_open=waveshare_sd_open;}
    return p;
}
int32_t render(void*,uint16_t* output,uint32_t w,uint32_t h){
    if(output!=runtime.artwork||w!=W||h!=H)return -1;
    core_started=::micros();
    pending=false;damage={0,0,0,0};
    if(!os){
        void* state=heap_caps_malloc(sizeof(PocketOS),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!state)return -2;
        os=new(state) PocketOS(platform());
        if(!os->init())return -3;
        os->set_target_fps(30);
        print(nullptr,"ATUM / RAITH / PocketOS | core init PASS");
    }
    while(!pending&&!scanout_error){os->loop();if(!pending)delay(1);}
    core_finished=::micros();
    return scanout_error?-4:1;
}
int32_t present(void*,const uint8_t* data,uint32_t w,uint32_t h){
    const uint32_t present_started=::micros();
    if(data!=runtime.wire||w!=W||h!=H){display_ready=false;return -1;}
    Rect dirty=force_full?Rect{0,0,width(rotation),height(rotation)}:damage;
    if(previous_wire&&!force_full)dirty=frame_delta(data,previous_wire,rotation);
    const uint32_t diff_done=::micros();
    ScanoutProfile scanout{};
    if(dirty.w&&dirty.h){
        if(!panel.present_region(data,bytes,rotation,dirty)){
            display_ready=false;return -1;
        }
        scanout=panel.profile();
        ++perf.panel_frames;
    }
    const uint32_t snapshot_started=::micros();
    if(previous_wire)remember_frame(previous_wire,data,dirty,rotation);
    perf.delta+=uint32_t(diff_done-present_started)+uint32_t(::micros()-snapshot_started);
    force_full=false;
    const uint32_t now=::millis();
    if(!perf.frames)perf.epoch=now;
    ++perf.frames;
    perf.core+=core_finished-core_started;
    perf.wire+=present_started-core_finished;
    perf.copy+=scanout.copy_us;perf.spi+=scanout.spi_us;
    perf.total_bytes+=scanout.bytes_sent;perf.stripes+=scanout.stripes;
    const uint32_t elapsed=now-perf.epoch;
    if(elapsed>=2000&&perf.frames>1){
        // Means in microseconds per frame; core includes pacing/touch/logic.
        // Interval FPS uses completed presents, not just Core's own counter.
        const unsigned fps10=unsigned(uint64_t(perf.frames-1)*10000u/elapsed);
        const auto mean=[](uint64_t total){return unsigned(total/perf.frames);};
        char line[120];
        std::snprintf(line,sizeof(line),"PERF fps=%u.%u core_us=%u wire_us=%u",fps10/10,fps10%10,mean(perf.core),mean(perf.wire));
        print(nullptr,line);
        std::snprintf(line,sizeof(line),"PERF copy_us=%u spi_us=%u bytes=%u stripes=%u",mean(perf.copy),mean(perf.spi),mean(perf.total_bytes),mean(perf.stripes));
        print(nullptr,line);
        std::snprintf(line,sizeof(line),"PERF diff_us=%u panel_frames=%u/%u",mean(perf.delta),unsigned(perf.panel_frames),unsigned(perf.frames));
        print(nullptr,line);
        perf=Performance{};
    }
    static bool first=true;
    if(first){first=false;print(nullptr,"PocketOS | first RAITH RGB565 scanout submitted | inspect AMOLED");}
    delay(1);return 0;
}
void fail(const char* reason){
    print(nullptr,reason);
    if(panel.ready())panel.draw([](unsigned,unsigned){return uint16_t(0xf800);});
}
}
void setup(){
    Serial.begin(115200);
    print(nullptr,"PocketOS | Waveshare AMOLED 1.8 V1 | ATUM boot");
    if(!panel.begin()||!runtime.allocate()){fail("Panel or PSRAM FAIL");return;}
    // Optional third PSRAM framebuffer; allocation failure retains original
    // damage-hint behavior. Never consume internal DMA-capable memory.
    previous_wire=static_cast<uint8_t*>(heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    print(nullptr,previous_wire?"PERF exact frame delta enabled":"PERF frame delta unavailable (PSRAM)");
    display_ready=true;
    sd_ready=panel.enable_sd()&&SD_MMC.setPins(2,1,3)&&SD_MMC.begin("/sdcard",true,false);
    if(sd_ready)sd_mb=uint32_t(SD_MMC.cardSize()/1048576ULL);
    print(nullptr,sd_ready?"SD mounted (PocketOS read-only)":"SD unavailable; embedded resources active");
}
void loop(){
    static bool attempted=false;
    if(!attempted&&display_ready){
        attempted=true;
        int32_t result=-99;
        runtime.boot(nullptr,render,present,result);
        fail("ATUM / RAITH returned unexpectedly | boot FAIL");
    }
    delay(1000);
}
