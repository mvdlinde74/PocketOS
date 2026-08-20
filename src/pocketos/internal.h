#pragma once

#include "pocketos/settings.h"
// The active target contributes pocket_os_settings.h through its include path.
// Core code consumes feature flags only; it never names the concrete target.

#include "pocketos/pocket_os.h"

#include <new>

#if defined(POCKET_OS_FREESTANDING)
#include "pocketos/freestanding_runtime.h"
#else
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#endif

namespace pocketos {

inline int clamp_int(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
inline float clamp_float(float v,float lo,float hi){return v<lo?lo:(v>hi?hi:v);}
inline int str_len(const char*s){int n=0;while(s&&*s++){++n;}return n;}
inline bool str_eq(const char*a,const char*b){if(!a)a="";if(!b)b="";while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
inline void str_copy(char*d,size_t n,const char*s){if(!d||!n)return;if(!s)s="";size_t i=0;for(;i+1<n&&s[i];++i)d[i]=s[i];d[i]=0;}
inline uint16_t rgb565(uint8_t r,uint8_t g,uint8_t b){return (uint16_t)(((r&0xF8u)<<8)|((g&0xFCu)<<3)|(b>>3));}
inline uint16_t mix565(uint16_t a,uint16_t b,uint8_t n){
    const int ar=(a>>11)&31,ag=(a>>5)&63,ab=a&31;
    const int br=(b>>11)&31,bg=(b>>5)&63,bb=b&31;
    return (uint16_t)((((ar*(255-n)+br*n)/255)<<11)|(((ag*(255-n)+bg*n)/255)<<5)|((ab*(255-n)+bb*n)/255));
}
inline void make_path(char*out,size_t n,const char*owner,const char*key){snprintf(out,n,"/%s/%s",owner?owner:"",key?key:"");}

struct RegistryEntry {
    uint32_t hash=0;
    char path[64]={};
    PocketOSValue value={};
    uint32_t changed_ms=0;
};

uint32_t registry_hash(const char* text);
bool value_equal(const PocketOSValue&a,const PocketOSValue&b);

template<size_t N>
class FixedRegistry {
public:
    bool set(const char*path,const PocketOSValue&value,uint32_t now){
        if(!path||!path[0])return false;
        const uint32_t h=registry_hash(path);int free_index=-1;
        for(size_t i=0;i<N;++i){
            RegistryEntry&e=entries_[i];
            if(e.hash==h&&str_eq(e.path,path)){if(value_equal(e.value,value))return true;e.value=value;e.changed_ms=now;return true;}
            if(e.hash==0&&free_index<0)free_index=(int)i;
        }
        if(free_index<0)return false;
        RegistryEntry&e=entries_[free_index];e.hash=h;str_copy(e.path,sizeof(e.path),path);e.value=value;e.changed_ms=now;++count_;return true;
    }
    bool get(const char*path,PocketOSValue&out)const{
        if(!path)return false;const uint32_t h=registry_hash(path);
        for(size_t i=0;i<N;++i){const RegistryEntry&e=entries_[i];if(e.hash==h&&str_eq(e.path,path)){out=e.value;return true;}}return false;
    }
    bool get_bool(const char*p,bool fb=false)const{PocketOSValue v;if(!get(p,v))return fb;if(v.type==PocketOSValueType::Bool)return v.b;if(v.type==PocketOSValueType::Int)return v.i!=0;return fb;}
    int get_int(const char*p,int fb=0)const{PocketOSValue v;if(!get(p,v))return fb;if(v.type==PocketOSValueType::Int)return (int)v.i;if(v.type==PocketOSValueType::Bool)return v.b?1:0;if(v.type==PocketOSValueType::Float)return (int)v.f;return fb;}
    float get_float(const char*p,float fb=0)const{PocketOSValue v;if(!get(p,v))return fb;if(v.type==PocketOSValueType::Float)return v.f;if(v.type==PocketOSValueType::Int)return (float)v.i;return fb;}
    const char* get_string(const char*p,const char*fb="")const{PocketOSValue v;if(!get(p,v)||v.type!=PocketOSValueType::String)return fb;static char scratch[4][40];static uint8_t slot=0;slot=(slot+1)&3;str_copy(scratch[slot],sizeof(scratch[slot]),v.s);return scratch[slot];}
    size_t size()const{return count_;}
    const RegistryEntry*nth(size_t n)const{size_t c=0;for(size_t i=0;i<N;++i){if(!entries_[i].hash)continue;if(c++==n)return &entries_[i];}return nullptr;}
private: RegistryEntry entries_[N]={};size_t count_=0;
};

struct DamageRect { int x=0,y=0,w=0,h=0; bool valid=false; };

class Graphics {
public:
    Graphics():font_(&pocket_os_system_font()){}
    void attach(uint16_t*buffer,size_t capacity,int width,int height);
    bool ready()const{return pixels_&&capacity_>=(size_t)width_*height_;}
    int width()const{return width_;} int height()const{return height_;}
    const uint16_t* pixels()const{return pixels_;}
    uint16_t* pixels(){return pixels_;}
    int stride()const{return width_;}

    void begin_frame();
    DamageRect damage()const{return damage_;}
    void clear(uint16_t c);
    void pixel(int x,int y,uint16_t c);
    void line(int x0,int y0,int x1,int y1,uint16_t c);
    void rect(int x,int y,int w,int h,uint16_t c);
    void fill_rect(int x,int y,int w,int h,uint16_t c);
    void round_rect(int x,int y,int w,int h,int r,uint16_t c,bool fill);
    void circle(int cx,int cy,int r,uint16_t c);
    void fill_circle(int cx,int cy,int r,uint16_t c);
    void triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c);
    void fill_triangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c);
    void text(int x,int y,int scale,uint16_t c,const char*text);
    void text(const PocketOSFont&font,int x,int y,int scale,uint16_t c,const char*text);
    int text_width(const char*text,int scale)const;
    int text_width(const PocketOSFont&font,const char*text,int scale)const;
    int text_height(int scale=1)const;
    int text_height(const PocketOSFont&font,int scale=1)const;
    void set_font(const PocketOSFont&font){font_=&font;}
    const PocketOSFont* font()const{return font_;}
    void image(const PocketOSImage&img,int x,int y,int scale,uint16_t mono_color);
    void image_scaled(const PocketOSImage&img,int x,int y,int w,int h,uint16_t mono_color);
    void fade_to(uint16_t color,uint8_t amount);
private:
    void damage(int x,int y,int w,int h);
    void glyph(const PocketOSFont&font,int x,int y,int scale,uint16_t c,uint8_t ch);
    static uint8_t mask_sample(const PocketOSSurface&surface,int x,int y);
    uint16_t*pixels_=nullptr;size_t capacity_=0;int width_=0,height_=0;DamageRect damage_={};
    const PocketOSFont*font_=nullptr;
};

enum ThemeSlot:uint8_t { ThemeBackgroundLow,ThemeBackgroundHigh,ThemeStandardLow,ThemeStandardHigh,ThemeAccentLow,ThemeAccentHigh,ThemeSlotCount };
struct Theme{uint16_t color[ThemeSlotCount]={};};

struct Animation {
    float* property=nullptr;
    float from=0.0f;
    float to=0.0f;
    uint32_t starts_ms=0;
    uint32_t duration_ms=0;
    bool active=false;
};

enum class LogLevel:uint8_t{Trace,Debug,Info,Warn,Error};
struct LogRecord{uint32_t seq=0,ms=0;LogLevel level=LogLevel::Info;char source[9]={};char message[64]={};};

class DriverContext;
class ServiceContext;
using DriverInitFn=bool(*)(DriverContext&);using DriverUpdateFn=void(*)(DriverContext&);
using ServiceInitFn=bool(*)(ServiceContext&);using ServiceUpdateFn=void(*)(ServiceContext&);
struct DriverDescriptor{char id[9]={};const char*description=nullptr;DriverInitFn init=nullptr;DriverUpdateFn update=nullptr;uint16_t period_ms=100;uint32_t last_ms=0;};
struct ServiceDescriptor{char id[9]={};const char*description=nullptr;ServiceInitFn init=nullptr;ServiceUpdateFn update=nullptr;uint16_t period_ms=100;uint32_t last_ms=0;};

class DriverContext{
public:DriverContext(PocketOS*os,const char*id):os_(os),id_(id){}
    void push(const char*k,const PocketOSValue&v);bool own_bool(const char*k,bool fb=false)const;int own_int(const char*k,int fb=0)const;const char*own_string(const char*k,const char*fb="")const;
    PocketOSPlatformState&hw();PocketOSPlatform&platform();PocketOS*os(){return os_;}
private:PocketOS*os_;const char*id_;};
class ServiceContext{
public:ServiceContext(PocketOS*os,const char*id):os_(os),id_(id){}
    bool driver_bool(const char*d,const char*k,bool fb=false)const;int driver_int(const char*d,const char*k,int fb=0)const;float driver_float(const char*d,const char*k,float fb=0)const;const char*driver_string(const char*d,const char*k,const char*fb="")const;
    void driver_push(const char*d,const char*k,const PocketOSValue&v);void push(const char*k,const PocketOSValue&v);PocketOSPlatformState&hw();PocketOSPlatform&platform();PocketOS*os(){return os_;}
private:PocketOS*os_;const char*id_;};

} // namespace pocketos

struct PocketOS::State {
    PocketOSPlatformState hw={};
    pocketos::FixedRegistry<32> core_registry;
    pocketos::FixedRegistry<96> driver_registry;
    pocketos::FixedRegistry<240> service_registry;
    pocketos::FixedRegistry<80> app_registry;
    pocketos::Graphics graphics;

    PocketOSApp*apps=nullptr;size_t app_count=0;int current_app=0;
    pocketos::DriverDescriptor drivers[12]={};size_t driver_count=0;
    pocketos::ServiceDescriptor services[10]={};size_t service_count=0;

    bool boot_active=true;bool boot_fade_started=false;uint32_t boot_started_ms=0;float boot_fade=0.0f;
    bool driver_init_ok[12]={};bool service_init_ok[10]={};
    pocketos::Animation animation_slots[12]={};
    float app_transition=1.0f;float quick_actions_progress=0.0f;float control_feedback=1.0f;
    int feedback_x=0;int feedback_y=0;

    bool dirty=true;uint32_t last_frame_ms=0,frame_count=0,fps_epoch_ms=0;float fps=0;uint32_t draw_us=0;
    bool video_frame_seen=false;uint32_t video_last_present_us=0;float video_frame_ms=0;
    bool previous_touch=false;int start_x=0,start_y=0,last_x=0,last_y=0;uint32_t gesture_started_ms=0;uint32_t old_left_count=0,old_right_count=0;
    bool quick_actions_open=false;
    int target_fps=50;bool animations=true;int audio_volume=70;bool audio_muted=false;int display_brightness=80;int ui_beep_hz=760;
    bool theme_dark=false;
    pocketos::Theme light={{pocketos::rgb565(255,255,255),pocketos::rgb565(230,230,230),pocketos::rgb565(110,110,110),pocketos::rgb565(15,15,15),pocketos::rgb565(20,96,164),pocketos::rgb565(43,148,235)}};
    pocketos::Theme dark={{pocketos::rgb565(0,22,40),pocketos::rgb565(34,34,34),pocketos::rgb565(105,105,105),pocketos::rgb565(245,245,245),pocketos::rgb565(22,93,158),pocketos::rgb565(43,148,235)}};
    pocketos::LogRecord logs[24]={};uint32_t log_write_seq=0,log_serial_seq=0;int log_min_level=1;bool log_serial=true;
    char alert_source[12]={},alert_title[32]={},alert_message[64]={};uint32_t alert_start=0,alert_duration=0;uint16_t alert_accent=0;bool alert_active=false;
};

static_assert(sizeof(PocketOS::State)<=PocketOS::STATE_STORAGE_BYTES,"PocketOS state storage too small");

namespace pocketos {
inline PocketOS::State*S(PocketOS*os){return os->state_;}
inline PocketOSPlatform&P(PocketOS*os){return os->platform_;}

// Core orchestration hooks.
void register_drivers(PocketOS&os);
void register_services(PocketOS&os);
void update_shell(PocketOS&os);
void dispatch_shell_event(PocketOS&os,const PocketOSEvent&event);
void render_shell_overlay(PocketOS&os);
bool shell_launch_app(PocketOS&os,const char*app_id);
void update_animations(PocketOS&os);
void animate(PocketOS&os,float*property,float target,uint32_t duration_ms,uint32_t delay_ms=0);
void update_boot(PocketOS&os);
void render_boot(PocketOS&os);
void publish_core_bridge(PocketOS&os);
void core_log(PocketOS&os,LogLevel level,const char*source,const char*fmt,...);

// GUI implementation.
void gui_page(PocketOS&os,const char*title,const char*subtitle);
void gui_panel(PocketOS&os,int x,int y,int w,int h,int radius,bool elevated);
void gui_button(PocketOS&os,int x,int y,int w,int h,const char*label,bool pressed,bool selected);
void gui_toggle(PocketOS&os,int x,int y,int w,bool on);
void gui_progress(PocketOS&os,int x,int y,int w,float value,uint16_t accent,bool knob);
void gui_metric(PocketOS&os,int x,int y,int w,int h,const char*label,const char*value,int style);
void gui_list_row(PocketOS&os,int x,int y,int w,const char*left,const char*right,bool selected);
void gui_status_chip(PocketOS&os,int x,int y,const char*text,bool good);
void gui_sparkline(PocketOS&os,int x,int y,int w,int h,const float*values,int count,uint16_t accent);
void gui_gauge(PocketOS&os,int cx,int cy,int radius,float value,uint16_t accent);
PocketOSListViewLayout gui_list_begin(PocketOS&os,PocketOSListViewState&state,const char*title,const char*subtitle,int count,int row_height);
void gui_list_item(PocketOS&os,const PocketOSListViewLayout&layout,int index,const char*primary,const char*secondary,const char*badge,bool warning,const PocketOSListViewState*state=nullptr);
void gui_list_end(PocketOS&os,const PocketOSListViewLayout&layout,const PocketOSListViewState&state);
bool gui_list_event(PocketOS&os,PocketOSListViewState&state,const PocketOSEvent&e,int count);

// Driver implementations.
bool driver_video_init(DriverContext&);void driver_video_update(DriverContext&);bool driver_video_present(PocketOS&);void driver_video_frame_complete(PocketOS&,uint32_t);
bool driver_audio_init(DriverContext&);void driver_audio_update(DriverContext&);
bool driver_input_init(DriverContext&);void driver_input_update(DriverContext&);
bool driver_sensors_init(DriverContext&);void driver_sensors_update(DriverContext&);
bool driver_storage_init(DriverContext&);void driver_storage_update(DriverContext&);
bool driver_network_init(DriverContext&);void driver_network_update(DriverContext&);
bool driver_serial_init(DriverContext&);void driver_serial_update(DriverContext&);

// Services.
bool service_video_init(ServiceContext&);void service_video_update(ServiceContext&);
bool service_datetime_init(ServiceContext&);void service_datetime_update(ServiceContext&);
bool service_orientation_init(ServiceContext&);void service_orientation_update(ServiceContext&);
bool service_power_init(ServiceContext&);void service_power_update(ServiceContext&);
bool service_storage_init(ServiceContext&);void service_storage_update(ServiceContext&);
bool service_network_init(ServiceContext&);void service_network_update(ServiceContext&);
bool service_audio_init(ServiceContext&);void service_audio_update(ServiceContext&);
bool service_theme_init(ServiceContext&);void service_theme_update(ServiceContext&);
bool service_logging_init(ServiceContext&);void service_logging_update(ServiceContext&);
}
