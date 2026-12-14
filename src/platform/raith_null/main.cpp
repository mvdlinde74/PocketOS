#include "pocketos/internal.h"
#ifdef POCKETOS_RAITH_LINUX
#include "raith_linux.h"
#include <filesystem>
#else
#include "raith_null.h"
#endif
#ifdef _WIN32
#include "target/windows/adapter.h"
#else
#include "target/posix/bootloader.h"
#endif
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>

#ifdef POCKETOS_RAITH_LINUX
using raith::linux_target::Computer;
#else
using raith::null_target::Computer;
#endif
namespace {
constexpr int W=800,H=480;
constexpr int32_t MAGIC=0x1337;
using FileResult=Filesystem::Result;

struct Adapter {
    Computer& vm;
    std::array<uint16_t,W*H> native{};
    unsigned presents=0;
    int orientation=90;
#ifdef POCKETOS_RAITH_LINUX
    bool escape_pending=false;
#endif
    uint64_t audio_frames=0, audio_anchor=0;
    const int16_t* pcm=nullptr;
    uint64_t pcm_count=0, pcm_cursor=0;
    uint32_t pcm_rate=0;
    uint8_t pcm_channels=0;
    bool pcm_loop=false;
    // Bounded, adapter-owned replacement clips; no allocation in audio pump.
    static constexpr size_t queue_capacity=128000;
    std::array<int16_t,queue_capacity> loop_clips[2]{};
    unsigned loop_clip_index=0;
    size_t pending_frames=0;
    unsigned tone_hz=0;
    uint64_t tone_left=0,tone_phase=0;
    explicit Adapter(Computer& machine):vm(machine){}
};
Adapter& a(void* p){return *static_cast<Adapter*>(p);}

void audio_update(Adapter& t) {
    auto& vm=t.vm;
    const uint64_t now=vm.timer.micros();
    const uint64_t due=(now-t.audio_anchor)*Audio::SAMPLE_RATE/1000000;
    if(!due)return;
#ifdef POCKETOS_RAITH_LINUX
    const uint32_t count=static_cast<uint32_t>(std::min<uint64_t>(std::min<uint64_t>(due,vm.audio.available()),4096));
    if(!count) return;
    // Never clear pending real PCM to make room for a new frame.
    t.audio_anchor=now;
#else
    const uint32_t count=static_cast<uint32_t>(std::min<uint64_t>(due,4096));
    t.audio_anchor=now;
    // The deterministic NULL sink consumes previous frames.
    vm.audio.clear();
#endif
    std::array<int16_t,8192> block{};
    uint32_t generated=0;
    for(uint32_t i=0;i<count;++i){
        if(t.pcm&&t.pcm_cursor/Audio::SAMPLE_RATE<t.pcm_count){
            const auto idx=(t.pcm_cursor/Audio::SAMPLE_RATE)*t.pcm_channels;
            block[2*i]=t.pcm[idx];
            block[2*i+1]=t.pcm[idx+(t.pcm_channels==2)];
            t.pcm_cursor+=t.pcm_rate;
            if(t.pcm_loop && t.pcm_cursor>=t.pcm_count*Audio::SAMPLE_RATE){
                t.pcm_cursor%=t.pcm_count*Audio::SAMPLE_RATE;
                if(t.pending_frames){
                    t.loop_clip_index=1-t.loop_clip_index;
                    t.pcm=t.loop_clips[t.loop_clip_index].data();
                    t.pcm_count=t.pending_frames;
                    t.pending_frames=0;
                    t.pcm_cursor%=t.pcm_count*Audio::SAMPLE_RATE;
                }
            }
            generated=i+1;
        }else if(t.tone_left){
            const int16_t sample=(t.tone_phase%Audio::SAMPLE_RATE<Audio::SAMPLE_RATE/2)?2000:-2000;
            block[2*i]=block[2*i+1]=sample;
            t.tone_phase+=t.tone_hz;
            --t.tone_left;
            generated=i+1;
        }
    }
    t.audio_frames+=vm.audio.write(block.data(),generated);
}

void update(void* p,PocketOSPlatformState* s) {
    auto& t=a(p);
    auto& vm=t.vm;
    audio_update(t);
    s->video_ready=s->touch_ready=s->buttons_ready=s->audio_ready=s->storage_ready=s->serial_ready=true;
#ifdef POCKETOS_RAITH_LINUX
    s->network_ready=false;
    s->audio_ready=vm.audio.ready();
#else
    s->network_ready=true;
#endif
    Touch::Contact contact{};
    s->touching=vm.touch.get(&contact,1)==1;
    if(s->touching){
        int x=contact.x,y=contact.y;
#ifdef POCKETOS_RAITH_LINUX
        // Inverse of the physical RGB565 rotation performed by blit().
        if(t.orientation==0){x=contact.y;y=W-1-contact.x;}
        if(t.orientation==180){x=H-1-contact.y;y=contact.x;}
        if(t.orientation==270){x=W-1-contact.x;y=H-1-contact.y;}
#endif
        s->touch_x=static_cast<uint16_t>(std::clamp(x,0,(t.orientation%180?W:H)-1));
        s->touch_y=static_cast<uint16_t>(std::clamp(y,0,(t.orientation%180?H:W)-1));
    }
    Keyboard::Event key{};
    while(vm.keyboard.read(key)){
        if(!key.pressed)continue;
#ifdef POCKETOS_RAITH_LINUX
        // USB HID / SDL scancode 41: Escape (host-only).
        if(key.key==41){t.escape_pending=true;continue;}
#endif
        if(key.key==80)++s->button_left_count;
        if(key.key==79)++s->button_right_count;
        if(key.key==44)++s->jump_count;
        if(key.key==40)++s->primary_count;
    }
    s->move_x=float(vm.keyboard.is_down(79))-float(vm.keyboard.is_down(80));
    s->move_y=float(vm.keyboard.is_down(82))-float(vm.keyboard.is_down(81));
    Gamepad::State game{};
    if(vm.gamepad.get(game)){
        if(!s->move_x)s->move_x=game.left_x/32767.0f;
        if(!s->move_y)s->move_y=game.left_y/32767.0f;
        s->look_x=game.right_x/32767.0f;
        s->look_y=game.right_y/32767.0f;
    }
    float ax=0,ay=0,az=0;
    s->imu_ready=vm.accelerometer.get(ax,ay,az)&&vm.gyroscope.get(s->gyro_x,s->gyro_y,s->gyro_z);
    s->accel_x=ax/9.80665f;s->accel_y=ay/9.80665f;s->accel_z=az/9.80665f;
    Clock::Time time{};
    s->rtc_ready=vm.clock.get_time(time);
    s->rtc_hour=time.hour;s->rtc_minute=time.minute;s->rtc_second=time.second;
    uint8_t battery=0;
    s->power_ready=vm.power.get_battery_percent(battery);
    s->battery_percent=battery;s->charging=vm.power.is_charging();s->usb_power=vm.power.is_external_power();
    s->storage_mb=vm.filesystem.free_bytes()/1048576u;
    int16_t samples[128];
    const uint32_t count=vm.microphone.read(samples,128);
    float peak=0;
    for(uint32_t i=0;i<count;++i)peak=std::max(peak,std::abs(float(samples[i]))/32768.0f);
    s->microphone_level=peak;
    s->wifi_scanning=false;
    s->wifi_count=vm.network.is_connected()?1:0;
    s->wifi_rssi=vm.network.is_connected()?-40:0;
    std::snprintf(s->wifi_ssid,sizeof s->wifi_ssid,"%s",vm.network.is_connected()?"RAITH-NULL":"-");
    // Feed the original console parser using the virtual byte stream.
    uint8_t ch=0;
    while(s->console_text_length<sizeof(s->console_text)-1&&vm.console.read(&ch,1)==1){
        if(ch=='\n'){++s->console_submit_count;break;}
        if(ch=='\b'){++s->console_backspace_count;break;}
        if(ch>=32)s->console_text[s->console_text_length++]=static_cast<char>(ch);
    }
    s->console_text[s->console_text_length]=0;
}
bool init(void* p,PocketOSPlatformState* s){if(!s)return false;update(p,s);return true;}
uint32_t millis(void* p){return static_cast<uint32_t>(a(p).vm.timer.millis());}
uint32_t micros(void* p){return static_cast<uint32_t>(a(p).vm.timer.micros());}
void delay(void* p,uint32_t ms){
#ifdef POCKETOS_RAITH_LINUX
    a(p).vm.delay(ms);
#else
    a(p).vm.timer.advance(uint64_t(ms)*1000);
#endif
}
uint16_t* framebuffer(void* p,size_t* n){if(n)*n=W*H;return a(p).native.data();}
void orientation(void* p,int d){a(p).orientation=d;}
void blit(void* p,int x,int y,int w,int h,const uint16_t* src,int stride){
    auto& t=a(p);
    if(!src||w<=0||h<=0||stride<w)return;
    auto& d=t.vm.display;
    if(t.orientation==90){
        for(int j=0;j<h;++j)d.blit_rgb565(x,y+j,w,1,src+j*stride);
    }else{
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            int px=x+i,py=y+j,dx=px,dy=py;
            if(t.orientation==0){dx=W-1-py;dy=px;}
            if(t.orientation==180){dx=py;dy=H-1-px;}
            if(t.orientation==270){dx=W-1-px;dy=H-1-py;}
            d.set_pixel(dx,dy,src[j*stride+i]);
        }
    }
    ++t.presents;
}
void console_write(void* p,const char* text){
    if(!text)return;
    auto& c=a(p).vm.console;
    c.write(text,static_cast<uint32_t>(std::strlen(text)));
    c.write("\n",1);
}
bool storage_read(void* p,const char* path,void* out,size_t cap,size_t* n){
    uint32_t size=0;
    if(n)*n=0;
    if(cap>UINT32_MAX)return false;
    auto r=a(p).vm.filesystem.read(path,out,static_cast<uint32_t>(cap),size);
    if(n)*n=size;
    return r==FileResult::Ok;
}
bool storage_write(void* p,const char* path,const void* data,size_t n){
    if(n>UINT32_MAX)return false;
    auto& fs=a(p).vm.filesystem;
    auto r=fs.update(path,data,static_cast<uint32_t>(n));
    if(r==FileResult::NotFound)r=fs.create(path,data,static_cast<uint32_t>(n));
    return r==FileResult::Ok;
}
int http(void* p,const char* method,const char* url,const char*,char* out,size_t cap){
    if(!out||!cap||cap>UINT32_MAX)return -1;
    out[0]=0;
    if(!method||std::strcmp(method,"GET"))return -1;
    uint32_t n=0;uint16_t status=0;
    if(!a(p).vm.http.get(url,out,static_cast<uint32_t>(cap-1),n,status,1000))return -1;
    out[n]=0;
    return status;
}
void scan(void*){} // Network has connection state, not a scan method.
bool play(void* p,const int16_t* data,size_t count,uint32_t rate,uint8_t channels){
    if(!data||!count||!rate||(channels!=1&&channels!=2))return false;
    auto& t=a(p);
#ifdef POCKETOS_RAITH_LINUX
    if(!t.vm.audio.ready()) return false;
#endif
    t.pcm=data;t.pcm_count=count;t.pcm_cursor=0;t.pcm_rate=rate;t.pcm_channels=channels;t.pcm_loop=false;t.pending_frames=0;
    return true;
}
bool loop_pcm(void* p,const int16_t* data,size_t count,uint32_t rate,uint8_t channels){
    auto& t=a(p);
    if(!data && !count){
        if(t.pcm_loop){t.pcm=nullptr;t.pcm_count=0;t.pcm_cursor=0;t.pcm_loop=false;t.pending_frames=0;}
        return true;
    }
    if(count>UINT32_MAX || rate<8000 || rate>192000 || !play(p,data,count,rate,channels))return false;
    t.pcm_loop=true;
    return true;
}
bool queue_loop_pcm(void* p,const int16_t* data,size_t count,uint32_t rate,uint8_t channels){
    auto& t=a(p);
    if(!t.pcm_loop || !data || !count || rate!=t.pcm_rate ||
       channels!=t.pcm_channels || (channels!=1 && channels!=2) ||
       count>Adapter::queue_capacity/channels)return false;
    std::copy_n(data,count*channels,t.loop_clips[1-t.loop_clip_index].data());
    t.pending_frames=count;
    return true;
}
void tone(void* p,int hz,int ms){
    auto& t=a(p);
#ifdef POCKETOS_RAITH_LINUX
    if(!t.vm.audio.ready()) return;
#endif
    t.tone_hz=static_cast<unsigned>(std::max(0,hz));
    t.tone_left=hz>0&&ms>0?uint64_t(ms)*Audio::SAMPLE_RATE/1000:0;
    t.tone_phase=0;
}
void volume(void* p,int v){a(p).vm.audio.set_volume(static_cast<uint8_t>(std::clamp(v,0,100)));}
void restart(void* p){a(p).vm.system.reset();}
bool quit(void* p){return a(p).vm.system.request!=raith::null_target::NullSystem::Request::None;}

PocketOSPlatform platform(Adapter& t){
    PocketOSPlatform p;
    p.user=&t;p.video_width=W;p.video_height=H;p.video_format=PocketOSPixelFormat::RGB565;
    p.button_count=2;p.init=init;p.update=update;p.millis=millis;p.micros=micros;p.delay_ms=delay;
    p.video_framebuffer=framebuffer;p.video_blit_rgb565=blit;p.video_orientation=orientation;
    p.console_write=console_write;p.serial_write=console_write;p.storage_read=storage_read;p.storage_write=storage_write;
    p.audio_play_pcm_s16=play;p.audio_tone=tone;p.audio_volume=volume;p.network_scan=scan;p.network_http=http;
    p.restart=restart;p.should_quit=quit;p.audio_loop_pcm_s16=loop_pcm;p.audio_queue_loop_pcm_s16=queue_loop_pcm;
    return p;
}

bool equal_pixels(const Adapter& t){
    if(t.orientation!=90)return false;
    const auto* bytes=static_cast<const uint8_t*>(t.vm.display.pixels());
    for(size_t i=0;i<t.native.size();++i)
        if(bytes[2*i]!=(t.native[i]>>8)||bytes[2*i+1]!=(t.native[i]&255u))return false;
    return true;
}
bool capture(const Adapter& t,const char* path){
    std::ofstream out(path,std::ios::binary);
    out<<"P6\n800 480\n255\n";
    const auto* bytes=static_cast<const uint8_t*>(t.vm.display.pixels());
    for(size_t i=0;i<t.native.size();++i){
        uint16_t v=static_cast<uint16_t>((uint16_t(bytes[2*i])<<8)|bytes[2*i+1]);
        unsigned r=v>>11,g=(v>>5)&63,b=v&31;
        const unsigned char rgb[]={static_cast<unsigned char>((r<<3)|(r>>2)),
            static_cast<unsigned char>((g<<2)|(g>>4)),static_cast<unsigned char>((b<<3)|(b>>2))};
        out.write(reinterpret_cast<const char*>(rgb),sizeof rgb);
    }
    out.close();
    return out.good();
}
bool command(Computer& vm,const std::string& line){
    return vm.console.input.push(reinterpret_cast<const uint8_t*>(line.data()),line.size())==line.size();
}
bool active(PocketOS& os,const char* id){
    auto* s=pocketos::S(&os);
    return !s->boot_active&&s->app_count&&s->current_app>=0&&
        size_t(s->current_app)<s->app_count&&!std::strcmp(s->apps[s->current_app].id,id)&&s->app_transition>=0.999f;
}
#ifdef POCKETOS_RAITH_LINUX
bool host_escape(PocketOS& os,Adapter& t){
    if(!t.escape_pending)return false;
    t.escape_pending=false;
    return pocketos::shell_escape(os);
}
#endif
bool tick(PocketOS& os,Adapter& t,unsigned count){
    for(unsigned i=0;i<count;++i){
        const auto before=t.presents;
#ifdef POCKETOS_RAITH_LINUX
        if(!t.vm.poll()) return false;
#endif
        os.loop();
#ifdef POCKETOS_RAITH_LINUX
        if(host_escape(os,t))return false;
#endif
        if(t.presents!=before&&!equal_pixels(t))return false;
#ifdef POCKETOS_RAITH_LINUX
        if(t.presents!=before&&!t.vm.present()) return false;
        t.vm.delay(20);
#else
        uint8_t sink[256];
        while(t.vm.console.output.pop(sink,sizeof sink)){}
        t.vm.timer.advance(20000);
#endif
    }
    return true;
}
struct Context {
    int32_t (*entry)(void*);
    Bootloader* boot=nullptr;
    unsigned calls=0;
#ifdef POCKETOS_RAITH_LINUX
    bool smoke=false,reset=false,expect_persistence=false;
#endif
};
int32_t run(void* opaque){
    auto& c=*static_cast<Context*>(opaque);
    ++c.calls;
    auto vm=std::make_unique<Computer>(*c.boot);
#ifndef POCKETOS_RAITH_LINUX
    vm->network.connect("RAITH-NULL","");
    vm->http.fixture("http://127.0.0.1:8088/",200,"RAITH NULL");
#endif
    auto t=std::make_unique<Adapter>(*vm);
    auto os=std::make_unique<PocketOS>(platform(*t));
#ifdef POCKETOS_RAITH_LINUX
    if(c.expect_persistence) {
        char persisted[8]{};
        uint32_t size=0;
        if(vm->filesystem.read("apps/probe",persisted,sizeof persisted,size)!=FileResult::Ok||
           size!=5||std::strcmp(persisted,"null")) return -13;
    }
    if(!os->init()) return -1;
    if(!c.smoke) {
        while(vm->poll()) {
            const auto before=t->presents;
            os->loop();
            if(host_escape(*os,*t))break;
            if(t->presents!=before&&!vm->present()) return -12;
            vm->delay(1);
        }
        c.reset=vm->system.request==raith::null_target::NullSystem::Request::Reset;
        return MAGIC;
    }
    if(!tick(*os,*t,240)||!active(*os,"LAUNCHER")||!capture(*t,"launcher.ppm"))return -1;
    if(!vm->audio.ready()||!t->audio_frames)return -1;
#else
    if(!os->init()||!tick(*os,*t,240)||!active(*os,"LAUNCHER")||!capture(*t,"launcher.ppm")||!t->audio_frames)return -1;
#endif
    auto* s=pocketos::S(os.get());
    // Keep an exact baseline and account explicitly for opt-in applications.
    constexpr size_t expected_apps=31+(POCKET_OS_APP_RIDDIM?1u:0u)+(POCKET_OS_APP_SPECTACLE?1u:0u);
    if(s->app_count!=expected_apps){
        std::fprintf(stderr,"App count mismatch: expected %zu, got %zu\n",expected_apps,s->app_count);
        return -2;
    }
    std::vector<std::string> apps;
    for(size_t i=0;i<s->app_count;++i)apps.emplace_back(s->apps[i].id);
    for(const auto& id:apps){
        if(!command(*vm,"app launch "+id+"\n")||!tick(*os,*t,18)||!active(*os,id.c_str())){
            std::fprintf(stderr,"App smoke failed: %s\n",id.c_str());return -3;
        }
#if POCKET_OS_APP_RIDDIM
        if(id=="RIDDIM"){
            if(!capture(*t,"riddim-pattern.ppm"))return -20;
            PocketOSAppContext app(os.get(),"RIDDIM");
            auto& current=s->apps[s->current_app];
            if(!current.fullscreen || t->native[0]!=pocketos::rgb565(18,23,29))return -20;
            PocketOSEvent preview{};
            preview.type=PocketOSEventType::Tap;
            preview.x=50;preview.y=52;
            if(!current.event || !current.event(app,preview) || !t->pcm || t->pcm_count!=25600 || t->pcm_rate!=16000 || t->pcm_channels!=1){
                std::fprintf(stderr,"RIDDIM preview PCM submission failed\n");return -13;
            }
            if(!tick(*os,*t,8) || !t->pcm_cursor){
                std::fprintf(stderr,"RIDDIM preview PCM did not advance\n");return -13;
            }
            std::puts("RIDDIM preview PCM submission and consumption PASS");
            auto tap=[&](int x,int y){
                PocketOSEvent e{};e.type=PocketOSEventType::Tap;
                e.x=static_cast<int16_t>(x);e.y=static_cast<int16_t>(y);
                return current.event(app,e);
            };
            const int row=(int(app.height())-152)/8;
            const int tab=int(app.width())-98, mute=int(app.width())-114;
            if(!tap(tab,52)||!tick(*os,*t,2)||!capture(*t,"riddim-mixer.ppm"))return -14;
            for(int track=0;track<8;++track)
                if(!tap(mute,109+track*row))return -14;
            if(!tap(50,52)||!t->pcm)return -14;
            for(uint64_t i=0;i<t->pcm_count;++i)if(t->pcm[i]!=0)return -14;
            for(int track=0;track<8;++track)
                if(!tap(mute,109+track*row))return -14;
            if(!tap(tab,52))return -14;
            std::puts("RIDDIM mixer mute UI and silent PCM PASS");
            if(!tap(320,52)||!t->pcm_loop||!t->pcm_count)return -15;
            // Put the source one sample before its boundary and let the normal
            // hosted audio pump cross it, without waiting a whole musical bar.
            const uint64_t end=t->pcm_count*Audio::SAMPLE_RATE;
            t->pcm_cursor=end-t->pcm_rate;
            if(!tick(*os,*t,8)||!t->pcm_loop||!t->pcm||t->pcm_cursor>=end/2)return -15;
            if(!tap(320,52)||t->pcm_loop||t->pcm)return -15;
            if(!tap(320,52)||!t->pcm_loop)return -15;
            if(!current.exit)return -15;
            current.exit(app);
            if(t->pcm_loop||t->pcm)return -15;
            std::puts("RIDDIM loop wrap, stop and exit PASS");
            // Slot two is independent from slot one; prove save/load restores
            // the selected pattern and its exact rendered audio.
            if(!tap(140,87)||!tap(214,87)||!tap(50,52)||!t->pcm)return -16;
            std::vector<int16_t> saved(t->pcm,t->pcm+t->pcm_count);
            if(!tap(78,109)||!tap(50,52)||!t->pcm)return -16;
            if(std::equal(saved.begin(),saved.end(),t->pcm))return -16;
            if(!tap(298,87)||!tap(50,52)||!t->pcm)return -16;
            if(t->pcm_count!=saved.size()||!std::equal(saved.begin(),saved.end(),t->pcm))return -16;
            if(!tap(30,87)||!tap(214,87))return -16;
            std::puts("RIDDIM bank UI and storage roundtrip PASS");
            if(!tap(320,52)||!t->pcm_loop)return -17;
            const auto* old_pcm=t->pcm;
            if(!tap(140,87)||!t->pending_frames||t->pcm!=old_pcm)return -17;
            // Last edit wins, and the playing pointer remains unchanged.
            if(!tap(78,109)||!t->pending_frames||t->pcm!=old_pcm)return -17;
            const auto expected=t->loop_clips[1-t->loop_clip_index][1];
            t->pcm_cursor=t->pcm_count*Audio::SAMPLE_RATE-t->pcm_rate;
            if(!tick(*os,*t,8)||t->pending_frames||t->pcm==old_pcm||t->pcm[1]!=expected)return -17;
            if(!tap(30,87)||!t->pending_frames||!tap(320,52)||t->pending_frames||t->pcm_loop)return -17;
            // Restore the saved bank after editing.
            if(!tap(298,87))return -17;
            std::puts("RIDDIM queued pattern/edit boundary and cancel PASS");
            if(!tap(50,52)||!t->pcm)return -18;
            std::vector<int16_t> before_synth(t->pcm,t->pcm+t->pcm_count);
            if(!tap(390,87)||!tap(100,109)||!tap(50,52)||!t->pcm)return -18;
            if(t->pcm_count!=before_synth.size()||std::equal(before_synth.begin(),before_synth.end(),t->pcm))return -18;
            if(!tap(298,87)||!tap(390,87))return -18;
            std::puts("RIDDIM synth editor PCM change PASS");
            if(!tap(510,87)||!tap(60,132)||!t->pcm_loop||t->pcm_count!=4*25600u)return -19;
            if(!tap(60,132)||t->pcm_loop)return -19;
            if(!tap(60,172)||!tap(350,132)||!tap(60,172)||!tap(450,132))return -19;
            if(!tap(60,132)||!t->pcm_loop||t->pcm_count!=4*25600u)return -19;
            // P02 is empty: the first bar must be silent, second must sound.
            for(size_t i=0;i<25600;++i)if(t->pcm[i])return -19;
            bool nonzero=false;
            for(size_t i=25600;i<51200;++i)nonzero|=t->pcm[i]!=0;
            if(!nonzero||!tap(60,132)||!tap(510,87))return -19;
            std::puts("RIDDIM song arrangement, playback and storage PASS");
            if(!tap(320,52)||!t->pcm_loop)return -20;
            if(!tap(int(app.width())-48,17)||!tick(*os,*t,18)||!active(*os,"LAUNCHER")||t->pcm_loop)return -20;
            std::puts("RIDDIM fullscreen HOME and loop cleanup PASS");
        }
#endif
#if POCKET_OS_APP_SPECTACLE
        if(id=="SPECTACLE"){
            // A 16:9 native show on the 800x480 landscape guest is letterboxed.
            if(!capture(*t,"spectacle.ppm"))return -21;
            for(int x=0;x<W;++x)if(t->native[x]!=0)return -21;
            bool colored=false;
            for(int y=15;y<H-15;++y)for(int x=0;x<W;++x)
                colored|=t->native[y*W+x]!=0;
            if(!colored)return -21;
            std::puts("SPECTACLE desktop letterboxed frame PASS");
        }
#endif
        if(id=="FOUNTAIN"&&!capture(*t,"fountain.ppm"))return -4;
        std::printf("APP PASS | %s\n",id.c_str());
    }
    if(!command(*vm,"app launch HELLO\n")||!tick(*os,*t,18)||!active(*os,"HELLO")||!capture(*t,"hello.ppm"))return -5;
    // Storage and HTTP travel through the same platform ABI used by apps.
    const char data[]="null";char out[8]={};size_t n=0;
    auto p=platform(*t);
    if(!p.storage_write(p.user,"apps/probe",data,sizeof data)||
       !p.storage_read(p.user,"apps/probe",out,sizeof out,&n)||n!=sizeof data||std::strcmp(data,out)||
       p.network_http(p.user,"GET","http://127.0.0.1:8088/",nullptr,out,sizeof out)!=-1)return -6;
    char response[32];
#ifdef POCKETOS_RAITH_LINUX
    if(p.network_http(p.user,"GET","http://127.0.0.1:8088/",nullptr,response,sizeof response)!=-1)return -7;
#else
    if(p.network_http(p.user,"GET","http://127.0.0.1:8088/",nullptr,response,sizeof response)!=200||
       std::strcmp(response,"RAITH NULL"))return -7;
#endif
    // Exercise injected touch through the actual HELLO event path.
    vm->touch.update(1,400,270,true);
    if(!tick(*os,*t,3))return -8;
    vm->touch.update(1,400,270,false);
    if(!tick(*os,*t,4)||!s->alert_active)return -9;
    if(!command(*vm,"app launch LAUNCHER\n")||!tick(*os,*t,18)||!active(*os,"LAUNCHER"))return -10;
#ifdef POCKETOS_RAITH_LINUX
    // Exercise the real host keyboard queue, including the app exit lifecycle.
    if(!command(*vm,"app launch HELLO\n")||!tick(*os,*t,18)||!active(*os,"HELLO"))return -22;
    vm->keyboard.inject(41,true);vm->keyboard.inject(41,false);
    if(!tick(*os,*t,18)||!active(*os,"LAUNCHER")||s->quick_actions_open||s->quick_actions_progress>0.01f)return -22;
    vm->keyboard.inject(41,true);vm->keyboard.inject(41,false);
    os->loop();
    if(!host_escape(*os,*t))return -22;
    // An explicitly opened PULSE overlay on HOME is still dismissible.
    PocketOSEvent pulse{};
    pulse.type=PocketOSEventType::SwipeDown;
    pocketos::dispatch_shell_event(*os,pulse);
    if(!s->quick_actions_open)return -22;
    vm->keyboard.inject(41,true);vm->keyboard.inject(41,false);
    if(!tick(*os,*t,18)||s->quick_actions_open||!active(*os,"LAUNCHER"))return -22;
    std::puts("Hosted Escape: app to HOME directly, next Escape exits; explicit PULSE dismisses PASS");
    std::printf("RAITH Linux PocketOS | %zu apps launched | %u presents | RGB565 exact | %llu queued audio frames\n",
#else
    std::printf("RAITH NULL PocketOS | %zu apps launched | %u presents | RGB565 exact | %llu virtual audio frames\n",
#endif
        apps.size(),t->presents,static_cast<unsigned long long>(t->audio_frames));
    p.restart(p.user);
    if(!p.should_quit(p.user))return -11;
#ifdef POCKETOS_RAITH_LINUX
    // Same reverse construction order as implicit RAII destruction.
    // Log the boundary so an allocator abort cannot hide the failing owner.
    std::fflush(stdout);
    std::fputs("TEARDOWN | PocketOS\n",stderr);
    os.reset();
    std::fputs("TEARDOWN | platform adapter\n",stderr);
    t.reset();
    std::fputs("TEARDOWN | RAITH computer\n",stderr);
    vm.reset();
    std::fputs("TEARDOWN | complete\n",stderr);
#endif
    return MAGIC;
}
}
#ifdef POCKETOS_RAITH_LINUX
int main(int argc,char** argv){
    const bool install=argc==2&&!std::strcmp(argv[1],"--install");
    const bool expect_persistence=argc==2&&!std::strcmp(argv[1],"--smoke-restart");
    const bool smoke=expect_persistence||(argc==2&&!std::strcmp(argv[1],"--smoke"));
    if(argc!=1&&!install&&!smoke) return 1;
    constexpr char storage[]="raith-boot.bin";
#ifdef _WIN32
    constexpr uint8_t image[]={0x42,0x4f,0x4f,0x54,0x04,0x00,0x03,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xe4,0xf2,0x7d,0x52,0xff,0x21};
#else
    constexpr uint8_t image[]={0x42,0x4f,0x4f,0x54,4,0,1,0,2,0,0,0,0,0,0,0,0x4e,0xc9,0x25,0x57,0xff,0x27};
#endif
    if(!install&&!std::filesystem::is_regular_file(storage)) {
        std::fputs("ATUM: no installed image; run --install explicitly\n",stderr);return 2;
    }
    Context c{run};c.smoke=smoke;c.expect_persistence=expect_persistence;
#ifdef _WIN32
    WindowsBootloader atum(storage,&c);
#else
    PosixBootloader atum(storage,&c);
#endif
    c.boot=&atum;
    if(!atum.capacity()) return 3;
    if(install) {
        for(size_t i=0;i<sizeof image;++i) if(!atum.write(i,image[i])) return 4;
    }
    for(size_t i=0;i<sizeof image;++i) {
        uint8_t value=0;
        if(!atum.read(i,&value)||value!=image[i]) {
            std::fputs("ATUM: trusted image mismatch; explicit reinstall required\n",stderr);return 5;
        }
    }
    if(install) return 0;
    do {
        c.calls=0;c.reset=false;
        int32_t result=-1;
        if(!atum.boot(0,&result)||result!=MAGIC||c.calls!=1) {
            std::fprintf(stderr,"ATUM -> RAITH -> PocketOS failed: %d\n",result);return 6;
        }
    } while(c.reset);
#ifdef _WIN32
    std::puts("ATUM -> RAITH Windows -> PocketOS PASS | 0x1337");
#else
    std::puts("ATUM -> RAITH Linux -> PocketOS PASS | 0x1337");
#endif
    return 0;
}
#else
int main(){
    // Same trusted v4 context trampoline as native PocketOS BURNER.
    constexpr uint8_t image[]={0x42,0x4f,0x4f,0x54,4,0,1,0,2,0,0,0,0,0,0,0,0x4e,0xc9,0x25,0x57,0xff,0x27};
    Context c{run};
    PosixBootloader atum("storage.bin",&c);c.boot=&atum;
    if(!atum.capacity())return 1;
    for(size_t i=0;i<sizeof image;++i)if(!atum.write(i,image[i]))return 2;
    int32_t result=-1;
    if(!atum.write(12,1)||atum.boot(0,&result)||result!=-1||c.calls||!atum.write(12,0))return 3;
    if(!atum.boot(0,&result)||result!=MAGIC||c.calls!=1){std::fprintf(stderr,"NULL boot returned %d\n",result);return 4;}
    std::puts("ATUM -> RAITH NULL -> PocketOS PASS | 0x1337");
}

#endif
