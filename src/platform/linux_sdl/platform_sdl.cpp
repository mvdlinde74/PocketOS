#include "pocketos/platform.h"

#if !defined(ARDUINO_ARCH_ESP32) && !defined(POCKET_OS_PLATFORM_GTEST)

// ============================================================================
// PocketOS Linux / SDL2 platform
// ============================================================================
// Deliberately does not include SDL headers.  The tiny ABI subset below is
// sufficient for PocketOS and SDL2 is loaded dynamically at runtime.
//
// Why?  A normal Ubuntu desktop often already has the SDL2 runtime installed
// even when libsdl2-dev is not.  This target therefore compiles with plain
// clang++ and only needs libSDL2-2.0.so.0 at runtime.
// ============================================================================

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <vector>

namespace {

using Uint8  = unsigned char;
using Uint16 = unsigned short;
using Uint32 = unsigned int;
using Sint32 = int;
using Sint64 = long long;
using SDL_AudioDeviceID = Uint32;
using SDL_AudioFormat = Uint16;

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

struct SDL_Rect { int x,y,w,h; };
struct SDL_DisplayMode {
    Uint32 format;
    int w,h,refresh_rate;
    void* driverdata;
};
struct SDL_Keysym { int scancode; Sint32 sym; Uint16 mod; Uint32 unused; };
struct SDL_KeyboardEvent {
    Uint32 type,timestamp,windowID;
    Uint8 state,repeat,padding2,padding3;
    SDL_Keysym keysym;
};
struct SDL_TextInputEvent {
    Uint32 type,timestamp,windowID;
    char text[32];
};
struct SDL_WindowEvent {
    Uint32 type,timestamp,windowID;
    Uint8 event,padding1,padding2,padding3;
    Sint32 data1,data2;
};
struct SDL_MouseMotionEvent {
    Uint32 type,timestamp,windowID,which,state;
    Sint32 x,y,xrel,yrel;
};
struct SDL_MouseButtonEvent {
    Uint32 type,timestamp,windowID,which;
    Uint8 button,state,clicks,padding1;
    Sint32 x,y;
};
struct SDL_TouchFingerEvent {
    Uint32 type,timestamp;
    Sint64 touchId,fingerId;
    float x,y,dx,dy,pressure;
    Uint32 windowID;
};
union SDL_Event {
    Uint32 type;
    SDL_KeyboardEvent key;
    SDL_TextInputEvent text;
    SDL_WindowEvent window;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
    SDL_TouchFingerEvent tfinger;
    Uint8 padding[56];
};
static_assert(sizeof(SDL_Event)==56,"SDL2 event ABI mismatch");

using SDL_AudioCallback = void(*)(void*, Uint8*, int);
struct SDL_AudioSpec {
    int freq;
    SDL_AudioFormat format;
    Uint8 channels;
    Uint8 silence;
    Uint16 samples;
    Uint16 padding;
    Uint32 size;
    SDL_AudioCallback callback;
    void* userdata;
};

constexpr Uint32 SDL_INIT_AUDIO  = 0x00000010u;
constexpr Uint32 SDL_INIT_VIDEO  = 0x00000020u;
constexpr Uint32 SDL_INIT_EVENTS = 0x00004000u;
constexpr Uint32 SDL_WINDOW_SHOWN = 0x00000004u;
constexpr int SDL_WINDOWPOS_CENTERED = 0x2FFF0000;
constexpr Uint32 SDL_RENDERER_ACCELERATED = 0x00000002u;
constexpr Uint32 SDL_RENDERER_PRESENTVSYNC = 0x00000004u;
constexpr Uint32 SDL_PIXELFORMAT_RGB565 = 0x15151002u;
constexpr int SDL_TEXTUREACCESS_STREAMING = 1;
constexpr SDL_AudioFormat AUDIO_S16SYS = 0x8010u;
constexpr int SDL_AUDIO_ALLOW_FREQUENCY_CHANGE = 0x00000001;

constexpr Uint32 SDL_QUIT            = 0x100;
constexpr Uint32 SDL_WINDOWEVENT     = 0x200;
constexpr Uint32 SDL_KEYDOWN         = 0x300;
constexpr Uint32 SDL_KEYUP           = 0x301;
constexpr Uint32 SDL_TEXTINPUT       = 0x303;
constexpr Uint32 SDL_MOUSEMOTION     = 0x400;
constexpr Uint32 SDL_MOUSEBUTTONDOWN = 0x401;
constexpr Uint32 SDL_MOUSEBUTTONUP   = 0x402;
constexpr Uint32 SDL_FINGERDOWN      = 0x700;
constexpr Uint32 SDL_FINGERUP        = 0x701;
constexpr Uint32 SDL_FINGERMOTION    = 0x702;
constexpr Uint8  SDL_BUTTON_LEFT     = 1;
constexpr Uint8  SDL_WINDOWEVENT_CLOSE = 14;

constexpr Sint32 SDLK_ESCAPE = 27;
constexpr Sint32 SDLK_BACKSPACE = 8;
constexpr Sint32 SDLK_RETURN = 13;
constexpr Sint32 SDLK_q = 'q';
constexpr Sint32 SDLK_LEFT  = 1073741904;
constexpr Sint32 SDLK_RIGHT = 1073741903;
constexpr Sint32 SDLK_i = 'i';
constexpr Sint32 SDLK_j = 'j';
constexpr Sint32 SDLK_k = 'k';
constexpr Sint32 SDLK_l = 'l';

struct SDLApi {
    void* library = nullptr;

    int (*Init)(Uint32) = nullptr;
    void (*Quit)() = nullptr;
    const char* (*GetError)() = nullptr;
    void (*Delay)(Uint32) = nullptr;

    SDL_Window* (*CreateWindow)(const char*,int,int,int,int,Uint32) = nullptr;
    Uint32 (*GetWindowID)(SDL_Window*) = nullptr;
    void (*SetWindowSize)(SDL_Window*,int,int) = nullptr;
    int (*GetCurrentDisplayMode)(int,SDL_DisplayMode*) = nullptr;
    void (*DestroyWindow)(SDL_Window*) = nullptr;
    SDL_Renderer* (*CreateRenderer)(SDL_Window*,int,Uint32) = nullptr;
    void (*DestroyRenderer)(SDL_Renderer*) = nullptr;
    SDL_Texture* (*CreateTexture)(SDL_Renderer*,Uint32,int,int,int) = nullptr;
    void (*DestroyTexture)(SDL_Texture*) = nullptr;
    int (*UpdateTexture)(SDL_Texture*,const SDL_Rect*,const void*,int) = nullptr;
    int (*SetTextureColorMod)(SDL_Texture*,Uint8,Uint8,Uint8) = nullptr;
    int (*RenderClear)(SDL_Renderer*) = nullptr;
    int (*RenderCopy)(SDL_Renderer*,SDL_Texture*,const SDL_Rect*,const SDL_Rect*) = nullptr;
    int (*RenderCopyEx)(SDL_Renderer*,SDL_Texture*,const SDL_Rect*,const SDL_Rect*,double,const void*,int) = nullptr;
    void (*RenderPresent)(SDL_Renderer*) = nullptr;
    int (*PollEvent)(SDL_Event*) = nullptr;
    void (*StartTextInput)() = nullptr;
    void (*StopTextInput)() = nullptr;

    SDL_AudioDeviceID (*OpenAudioDevice)(const char*,int,const SDL_AudioSpec*,SDL_AudioSpec*,int) = nullptr;
    void (*CloseAudioDevice)(SDL_AudioDeviceID) = nullptr;
    void (*PauseAudioDevice)(SDL_AudioDeviceID,int) = nullptr;
    int (*QueueAudio)(SDL_AudioDeviceID,const void*,Uint32) = nullptr;
    Uint32 (*DequeueAudio)(SDL_AudioDeviceID,void*,Uint32) = nullptr;
    Uint32 (*GetQueuedAudioSize)(SDL_AudioDeviceID) = nullptr;
    void (*ClearQueuedAudio)(SDL_AudioDeviceID) = nullptr;

    bool load() {
        const char* candidates[]={"libSDL2-2.0.so.0","libSDL2.so",nullptr};
        for(int i=0;candidates[i]&&!library;++i)library=dlopen(candidates[i],RTLD_NOW|RTLD_LOCAL);
        if(!library)return false;

#define LOAD_SDL(field,name) do { field=reinterpret_cast<decltype(field)>(dlsym(library,name)); if(!field)return false; } while(0)
        LOAD_SDL(Init,"SDL_Init");
        LOAD_SDL(Quit,"SDL_Quit");
        LOAD_SDL(GetError,"SDL_GetError");
        LOAD_SDL(Delay,"SDL_Delay");
        LOAD_SDL(CreateWindow,"SDL_CreateWindow");
        LOAD_SDL(GetWindowID,"SDL_GetWindowID");
        LOAD_SDL(SetWindowSize,"SDL_SetWindowSize");
        LOAD_SDL(GetCurrentDisplayMode,"SDL_GetCurrentDisplayMode");
        LOAD_SDL(DestroyWindow,"SDL_DestroyWindow");
        LOAD_SDL(CreateRenderer,"SDL_CreateRenderer");
        LOAD_SDL(DestroyRenderer,"SDL_DestroyRenderer");
        LOAD_SDL(CreateTexture,"SDL_CreateTexture");
        LOAD_SDL(DestroyTexture,"SDL_DestroyTexture");
        LOAD_SDL(UpdateTexture,"SDL_UpdateTexture");
        LOAD_SDL(SetTextureColorMod,"SDL_SetTextureColorMod");
        LOAD_SDL(RenderClear,"SDL_RenderClear");
        LOAD_SDL(RenderCopy,"SDL_RenderCopy");
        LOAD_SDL(RenderCopyEx,"SDL_RenderCopyEx");
        LOAD_SDL(RenderPresent,"SDL_RenderPresent");
        LOAD_SDL(PollEvent,"SDL_PollEvent");
        LOAD_SDL(StartTextInput,"SDL_StartTextInput");
        LOAD_SDL(StopTextInput,"SDL_StopTextInput");
        LOAD_SDL(OpenAudioDevice,"SDL_OpenAudioDevice");
        LOAD_SDL(CloseAudioDevice,"SDL_CloseAudioDevice");
        LOAD_SDL(PauseAudioDevice,"SDL_PauseAudioDevice");
        LOAD_SDL(QueueAudio,"SDL_QueueAudio");
        LOAD_SDL(DequeueAudio,"SDL_DequeueAudio");
        LOAD_SDL(GetQueuedAudioSize,"SDL_GetQueuedAudioSize");
        LOAD_SDL(ClearQueuedAudio,"SDL_ClearQueuedAudio");
#undef LOAD_SDL
        return true;
    }

    ~SDLApi(){ if(library)dlclose(library); }
};

struct LinuxSDLState {
    static constexpr int REPL_WIDTH=720;
    static constexpr int REPL_HEIGHT=560;
    SDLApi sdl;
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    SDL_Texture* texture=nullptr;
    SDL_Window* repl_window=nullptr;
    SDL_Renderer* repl_renderer=nullptr;
    SDL_Texture* repl_texture=nullptr;
    Uint32 window_id=0;
    Uint32 repl_window_id=0;
    SDL_AudioDeviceID audio_out=0;
    SDL_AudioDeviceID audio_in=0;
    int audio_rate=48000;
    int volume=70;
    int brightness=80;
    int orientation=0;
    bool quit=false;
    bool key_i=false,key_j=false,key_k=false,key_l=false;
    uint32_t scan_finish_ms=0;
    PocketOSPlatformState* state=nullptr;
    std::vector<uint16_t> framebuffer;
    std::vector<uint16_t> repl_framebuffer;

    using Clock=std::chrono::steady_clock;
    Clock::time_point start=Clock::now();

    uint32_t ms()const{
        return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
    }
    uint32_t us()const{
        return (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    }
};

LinuxSDLState PLATFORM;
volatile std::sig_atomic_t STOP_REQUESTED=0;

void request_stop(int){STOP_REQUESTED=1;}

void platform_shutdown(void*){
    auto&s=PLATFORM;
    if(s.audio_in&&s.sdl.CloseAudioDevice)s.sdl.CloseAudioDevice(s.audio_in);
    if(s.audio_out&&s.sdl.CloseAudioDevice)s.sdl.CloseAudioDevice(s.audio_out);
    if(s.texture&&s.sdl.DestroyTexture)s.sdl.DestroyTexture(s.texture);
    if(s.repl_texture&&s.sdl.DestroyTexture)s.sdl.DestroyTexture(s.repl_texture);
    if(s.renderer&&s.sdl.DestroyRenderer)s.sdl.DestroyRenderer(s.renderer);
    if(s.repl_renderer&&s.sdl.DestroyRenderer)s.sdl.DestroyRenderer(s.repl_renderer);
    if(s.window&&s.sdl.DestroyWindow)s.sdl.DestroyWindow(s.window);
    if(s.repl_window&&s.sdl.DestroyWindow)s.sdl.DestroyWindow(s.repl_window);
    if(s.sdl.StopTextInput)s.sdl.StopTextInput();
    if(s.sdl.Quit)s.sdl.Quit();
    s.audio_in=0;s.audio_out=0;s.texture=nullptr;s.renderer=nullptr;s.window=nullptr;
    s.repl_texture=nullptr;s.repl_renderer=nullptr;s.repl_window=nullptr;
}

void set_touch(PocketOSPlatformState&st,int x,int y,bool down){
    auto&s=PLATFORM;
    int source_x=x;
    int source_y=y;
    if(s.orientation==90){source_x=y;source_y=447-x;}
    else if(s.orientation==180){source_x=367-x;source_y=447-y;}
    else if(s.orientation==270){source_x=367-y;source_y=x;}
    st.touch_x=(uint16_t)std::clamp(source_x,0,367);
    st.touch_y=(uint16_t)std::clamp(source_y,0,447);
    st.touching=down;
}

bool platform_init(void*,PocketOSPlatformState*state){
    auto&s=PLATFORM;
    s.state=state;
    s.quit=false;
    STOP_REQUESTED=0;
    std::signal(SIGINT,request_stop);
    std::signal(SIGTERM,request_stop);
    s.start=LinuxSDLState::Clock::now();
    s.framebuffer.assign(368u*448u,0);
    s.repl_framebuffer.assign(
        static_cast<size_t>(LinuxSDLState::REPL_WIDTH) *
        LinuxSDLState::REPL_HEIGHT, 0);

    if(!s.sdl.load()){
        std::fprintf(stderr,"PocketOS SDL: SDL2 runtime not found. Install: sudo apt install libsdl2-2.0-0\n");
        return false;
    }

    if(s.sdl.Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS)!=0){
        std::fprintf(stderr,"PocketOS SDL: SDL_Init failed: %s\n",s.sdl.GetError());
        return false;
    }

    int window_x=SDL_WINDOWPOS_CENTERED;
    int window_y=SDL_WINDOWPOS_CENTERED;
    int repl_x=SDL_WINDOWPOS_CENTERED;
    int repl_y=SDL_WINDOWPOS_CENTERED;
    SDL_DisplayMode display{};
    if(s.sdl.GetCurrentDisplayMode(0,&display)==0&&display.w>=1160){
        const int total_width=LinuxSDLState::REPL_WIDTH+32+368;
        repl_x=std::max(24,(display.w-total_width)/2);
        repl_y=std::max(24,(display.h-LinuxSDLState::REPL_HEIGHT)/2);
        window_x=repl_x+LinuxSDLState::REPL_WIDTH+32;
        window_y=std::max(24,(display.h-448)/2);
    }
    s.window=s.sdl.CreateWindow("PocketOS - Linux SDL",window_x,window_y,368,448,SDL_WINDOW_SHOWN);
    if(!s.window){
        std::fprintf(stderr,"PocketOS SDL: CreateWindow failed: %s\n",s.sdl.GetError());
        return false;
    }

    s.renderer=s.sdl.CreateRenderer(s.window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!s.renderer)s.renderer=s.sdl.CreateRenderer(s.window,-1,0);
    if(!s.renderer){
        std::fprintf(stderr,"PocketOS SDL: CreateRenderer failed: %s\n",s.sdl.GetError());
        return false;
    }

    s.texture=s.sdl.CreateTexture(s.renderer,SDL_PIXELFORMAT_RGB565,SDL_TEXTUREACCESS_STREAMING,368,448);
    if(!s.texture){
        std::fprintf(stderr,"PocketOS SDL: CreateTexture RGB565 failed: %s\n",s.sdl.GetError());
        return false;
    }

    s.repl_window=s.sdl.CreateWindow("PocketOS REPL",repl_x,repl_y,
        LinuxSDLState::REPL_WIDTH,LinuxSDLState::REPL_HEIGHT,SDL_WINDOW_SHOWN);
    if(!s.repl_window){
        std::fprintf(stderr,"PocketOS SDL: Create REPL window failed: %s\n",s.sdl.GetError());
        return false;
    }
    s.repl_renderer=s.sdl.CreateRenderer(s.repl_window,-1,
        SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!s.repl_renderer)s.repl_renderer=s.sdl.CreateRenderer(s.repl_window,-1,0);
    if(!s.repl_renderer){
        std::fprintf(stderr,"PocketOS SDL: Create REPL renderer failed: %s\n",s.sdl.GetError());
        return false;
    }
    s.repl_texture=s.sdl.CreateTexture(s.repl_renderer,SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,LinuxSDLState::REPL_WIDTH,
        LinuxSDLState::REPL_HEIGHT);
    if(!s.repl_texture){
        std::fprintf(stderr,"PocketOS SDL: Create REPL texture failed: %s\n",s.sdl.GetError());
        return false;
    }
    s.window_id=s.sdl.GetWindowID(s.window);
    s.repl_window_id=s.sdl.GetWindowID(s.repl_window);
    s.sdl.StartTextInput();

    state->video_ready=true;
    state->touch_ready=true;
    state->buttons_ready=true;
    state->imu_ready=true;
    state->rtc_ready=true;
    state->power_ready=true;
    state->storage_ready=true;
    state->network_ready=true;
    state->serial_ready=true;
    state->battery_percent=100;
    state->battery_mv=4200;
    state->usb_power=true;
    state->charging=false;

    struct statvfs fs{};
    if(statvfs(".",&fs)==0){
        const unsigned long long bytes=(unsigned long long)fs.f_bavail*(unsigned long long)fs.f_frsize;
        state->storage_mb=(uint32_t)(bytes/(1024ull*1024ull));
    }

    SDL_AudioSpec wanted{};
    SDL_AudioSpec got{};
    wanted.freq=48000;
    wanted.format=AUDIO_S16SYS;
    wanted.channels=1;
    wanted.samples=512;
    s.audio_out=s.sdl.OpenAudioDevice(nullptr,0,&wanted,&got,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if(s.audio_out){
        s.audio_rate=got.freq?got.freq:wanted.freq;
        s.sdl.PauseAudioDevice(s.audio_out,0);
        state->audio_ready=true;
    }

    SDL_AudioSpec capture_got{};
    s.audio_in=s.sdl.OpenAudioDevice(nullptr,1,&wanted,&capture_got,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if(s.audio_in)s.sdl.PauseAudioDevice(s.audio_in,0);

    std::puts("PocketOS Linux SDL controls:");
    std::puts("  mouse / touch     = touchscreen");
    std::puts("  LEFT / RIGHT      = hardware buttons");
    std::puts("  I J K L           = simulated IMU motion");
    std::puts("  ESC / Q           = quit");
    std::puts("  REPL window       = type commands, Enter executes");
    std::puts("");
    return true;
}

void update_rtc(PocketOSPlatformState&st){
    const std::time_t now=std::time(nullptr);
    std::tm local{};
    localtime_r(&now,&local);
    st.rtc_hour=local.tm_hour;
    st.rtc_minute=local.tm_min;
    st.rtc_second=local.tm_sec;
}

void update_imu(PocketOSPlatformState&st){
    auto&s=PLATFORM;
    const float step=0.55f;
    st.accel_x=(s.key_l?step:0.0f)-(s.key_j?step:0.0f);
    st.accel_y=(s.key_k?step:0.0f)-(s.key_i?step:0.0f);
    const float horizontal=st.accel_x*st.accel_x+st.accel_y*st.accel_y;
    st.accel_z=std::sqrt(std::max(0.05f,1.0f-horizontal));
    const float gyro_step=90.0f;
    st.gyro_x=(s.key_k?gyro_step:0.0f)-(s.key_i?gyro_step:0.0f);
    st.gyro_y=(s.key_l?gyro_step:0.0f)-(s.key_j?gyro_step:0.0f);
    st.gyro_z=((s.key_i&&s.key_l)?gyro_step:0.0f)-
              ((s.key_k&&s.key_j)?gyro_step:0.0f);
}

void update_microphone(PocketOSPlatformState&st){
    auto&s=PLATFORM;
    if(!s.audio_in){ st.microphone_level*=0.9f; return; }
    const Uint32 queued=s.sdl.GetQueuedAudioSize(s.audio_in);
    if(queued<sizeof(short)){st.microphone_level*=0.92f;return;}
    short samples[256];
    const Uint32 want=std::min<Uint32>(queued,sizeof(samples));
    const Uint32 got=s.sdl.DequeueAudio(s.audio_in,samples,want);
    int peak=0;
    for(Uint32 i=0;i<got/sizeof(short);++i)peak=std::max(peak,std::abs((int)samples[i]));
    const float level=std::min(1.0f,peak/32768.0f);
    st.microphone_level=st.microphone_level*0.72f+level*0.28f;
}

void platform_update(void*,PocketOSPlatformState*state){
    auto&s=PLATFORM;
    state->repl_text_length=0;
    state->repl_text[0]=0;
    state->repl_backspace_count=0;
    state->repl_submit_count=0;
    SDL_Event e{};
    while(s.sdl.PollEvent(&e)){
        switch(e.type){
            case SDL_QUIT: s.quit=true; break;
            case SDL_WINDOWEVENT:
                if(e.window.event==SDL_WINDOWEVENT_CLOSE)s.quit=true;
                break;
            case SDL_MOUSEBUTTONDOWN:
                if(e.button.windowID==s.window_id&&e.button.button==SDL_BUTTON_LEFT)set_touch(*state,e.button.x,e.button.y,true);
                break;
            case SDL_MOUSEBUTTONUP:
                if(e.button.windowID==s.window_id&&e.button.button==SDL_BUTTON_LEFT)set_touch(*state,e.button.x,e.button.y,false);
                break;
            case SDL_MOUSEMOTION:
                if(e.motion.windowID==s.window_id&&state->touching)set_touch(*state,e.motion.x,e.motion.y,true);
                break;
            case SDL_FINGERDOWN:
            case SDL_FINGERMOTION:
                set_touch(*state,(int)(e.tfinger.x*(s.orientation%180?448.0f:368.0f)),(int)(e.tfinger.y*(s.orientation%180?368.0f:448.0f)),true);
                break;
            case SDL_FINGERUP:
                set_touch(*state,(int)(e.tfinger.x*(s.orientation%180?448.0f:368.0f)),(int)(e.tfinger.y*(s.orientation%180?368.0f:448.0f)),false);
                break;
            case SDL_KEYDOWN:
                if(e.key.repeat)break;
                if(e.key.windowID==s.repl_window_id){
                    if(e.key.keysym.sym==SDLK_BACKSPACE&&state->repl_backspace_count<255)++state->repl_backspace_count;
                    else if(e.key.keysym.sym==SDLK_RETURN&&state->repl_submit_count<255)++state->repl_submit_count;
                    else if(e.key.keysym.sym==SDLK_ESCAPE){state->repl_text_length=0;state->repl_text[0]=0;}
                    break;
                }
                if(e.key.keysym.sym==SDLK_ESCAPE||e.key.keysym.sym==SDLK_q)s.quit=true;
                else if(e.key.keysym.sym==SDLK_LEFT)++state->button_left_count;
                else if(e.key.keysym.sym==SDLK_RIGHT)++state->button_right_count;
                else if(e.key.keysym.sym==SDLK_i)s.key_i=true;
                else if(e.key.keysym.sym==SDLK_j)s.key_j=true;
                else if(e.key.keysym.sym==SDLK_k)s.key_k=true;
                else if(e.key.keysym.sym==SDLK_l)s.key_l=true;
                break;
            case SDL_TEXTINPUT:
                if(e.text.windowID==s.repl_window_id){
                    for(size_t i=0;e.text.text[i]&&state->repl_text_length+1<sizeof(state->repl_text);++i){
                        state->repl_text[state->repl_text_length++]=e.text.text[i];
                    }
                    state->repl_text[state->repl_text_length]=0;
                }
                break;
            case SDL_KEYUP:
                if(e.key.keysym.sym==SDLK_i)s.key_i=false;
                else if(e.key.keysym.sym==SDLK_j)s.key_j=false;
                else if(e.key.keysym.sym==SDLK_k)s.key_k=false;
                else if(e.key.keysym.sym==SDLK_l)s.key_l=false;
                break;
            default: break;
        }
    }

    update_rtc(*state);
    update_imu(*state);
    update_microphone(*state);

    if(state->wifi_scanning&&s.scan_finish_ms&&s.ms()>=s.scan_finish_ms){
        state->wifi_scanning=false;
        state->wifi_count=3;
        state->wifi_rssi=-42;
        std::strncpy(state->wifi_ssid,"PocketOS-Lab",sizeof(state->wifi_ssid)-1);
        state->wifi_ssid[sizeof(state->wifi_ssid)-1]=0;
        s.scan_finish_ms=0;
    }
}

uint16_t* video_framebuffer(void*,size_t*capacity){
    auto&s=PLATFORM;
    if(capacity)*capacity=s.framebuffer.size();
    return s.framebuffer.data();
}

uint16_t* repl_framebuffer(void*,size_t*capacity){
    auto&s=PLATFORM;
    if(capacity)*capacity=s.repl_framebuffer.size();
    return s.repl_framebuffer.data();
}

void video_blit_rgb565(void*,int x,int y,int w,int h,const uint16_t*pixels,int stride){
    auto&s=PLATFORM;
    if(!s.texture||!s.renderer||!pixels||w<=0||h<=0)return;
    SDL_Rect rect{x,y,w,h};
    const uint32_t t0=s.us();
    s.sdl.UpdateTexture(s.texture,&rect,pixels,stride*(int)sizeof(uint16_t));
    s.sdl.RenderClear(s.renderer);
    if(s.orientation==0){
        s.sdl.RenderCopy(s.renderer,s.texture,nullptr,nullptr);
    }else{
        SDL_Rect destination=s.orientation%180==0
            ? SDL_Rect{0,0,368,448} : SDL_Rect{40,-40,368,448};
        s.sdl.RenderCopyEx(s.renderer,s.texture,nullptr,&destination,
                           (double)s.orientation,nullptr,0);
    }
    s.sdl.RenderPresent(s.renderer);
    if(s.state){
        s.state->video_blit_us=s.us()-t0;
        s.state->video_bytes_last=(uint32_t)w*(uint32_t)h*2u;
        s.state->video_regions_last=1;
    }
}

void video_brightness(void*,int percent){
    auto&s=PLATFORM;
    s.brightness=std::clamp(percent,5,100);
    if(s.texture&&s.sdl.SetTextureColorMod){
        const Uint8 v=(Uint8)(255*s.brightness/100);
        s.sdl.SetTextureColorMod(s.texture,v,v,v);
    }
}

void video_orientation(void*,int degrees){
    auto&s=PLATFORM;
    s.orientation=degrees;
    if(s.window&&s.sdl.SetWindowSize){
        s.sdl.SetWindowSize(s.window,degrees%180?448:368,degrees%180?368:448);
    }
}

void repl_blit_rgb565(void*,const uint16_t*pixels,int width,int height){
    auto&s=PLATFORM;
    if(!s.repl_texture||!s.repl_renderer||!pixels||
       width!=LinuxSDLState::REPL_WIDTH||height!=LinuxSDLState::REPL_HEIGHT)return;
    s.sdl.UpdateTexture(s.repl_texture,nullptr,pixels,width*(int)sizeof(uint16_t));
    s.sdl.RenderClear(s.repl_renderer);
    s.sdl.RenderCopy(s.repl_renderer,s.repl_texture,nullptr,nullptr);
    s.sdl.RenderPresent(s.repl_renderer);
}

void audio_volume(void*,int percent){ PLATFORM.volume=std::clamp(percent,0,100); }

void audio_tone(void*,int hz,int duration_ms){
    auto&s=PLATFORM;
    if(!s.audio_out||hz<=0||duration_ms<=0)return;
    const int frames=std::max(1,s.audio_rate*duration_ms/1000);
    std::vector<short> pcm((size_t)frames);
    const double step=6.28318530717958647692*(double)hz/(double)s.audio_rate;
    const double amp=11000.0*(double)s.volume/100.0;
    for(int i=0;i<frames;++i){
        const double envelope=std::min(1.0,std::min(i/120.0,(frames-i)/160.0));
        pcm[(size_t)i]=(short)(std::sin(step*i)*amp*std::max(0.0,envelope));
    }
    s.sdl.ClearQueuedAudio(s.audio_out);
    s.sdl.QueueAudio(s.audio_out,pcm.data(),(Uint32)(pcm.size()*sizeof(short)));
}

void network_scan(void*){
    auto&s=PLATFORM;
    if(!s.state)return;
    s.state->wifi_scanning=true;
    s.state->wifi_count=0;
    s.scan_finish_ms=s.ms()+650;
}

void serial_write(void*,const char*text){
    if(text&&*text){
        std::printf("%s\n",text);
        std::fflush(stdout);
    }
}

void restart(void*){
    char exe[4096];
    const ssize_t n=readlink("/proc/self/exe",exe,sizeof(exe)-1);
    if(n>0){
        exe[n]=0;
        platform_shutdown(nullptr);
        execl(exe,exe,(char*)nullptr);
    }
    std::exit(0);
}

bool should_quit(void*){ return PLATFORM.quit||STOP_REQUESTED!=0; }

uint32_t milliseconds(void*){return PLATFORM.ms();}
uint32_t microseconds(void*){return PLATFORM.us();}
void delay_ms(void*,uint32_t ms){if(PLATFORM.sdl.Delay)PLATFORM.sdl.Delay(ms);}

} // namespace

PocketOSPlatform pocket_os_platform_default(){
    PocketOSPlatform p;
    p.video_width=368;
    p.video_height=448;
    p.init=platform_init;
    p.shutdown=platform_shutdown;
    p.update=platform_update;
    p.millis=milliseconds;
    p.micros=microseconds;
    p.delay_ms=delay_ms;
    p.video_framebuffer=video_framebuffer;
    p.video_blit_rgb565=video_blit_rgb565;
    p.video_brightness=video_brightness;
    p.video_orientation=video_orientation;
    p.repl_width=LinuxSDLState::REPL_WIDTH;
    p.repl_height=LinuxSDLState::REPL_HEIGHT;
    p.repl_framebuffer=repl_framebuffer;
    p.repl_blit_rgb565=repl_blit_rgb565;
    p.audio_tone=audio_tone;
    p.audio_volume=audio_volume;
    p.network_scan=network_scan;
    p.serial_write=serial_write;
    p.restart=restart;
    p.should_quit=should_quit;
    return p;
}

#endif
