#include "apps/app_support.h"
#include "pocketos/app.h"
#include "apps/system/runtime.h"
#include "apps/system/layout.h"
#if POCKET_OS_APP_SYSTEM
#if defined(POCKET_OS_FREESTANDING)
#include "pocketos/freestanding_runtime.h"
#else
#include <stdio.h>
#include <string.h>
#endif

namespace {
enum class Page { Overview, Memory, Storage, Power, Registry, Log, Perf };
struct Entry{Page page;const char* title;const char* detail;};
constexpr Entry pages[]={
    {Page::Overview,"System","CORE"},
    {Page::Memory,"Memory",POCKET_OS_APP_RAM?"RAM":nullptr},
#if POCKET_OS_SERVICE_STORAGE
    {Page::Storage,"Storage",POCKET_OS_APP_STORAGE?"STORAGE":nullptr},
#endif
#if POCKET_OS_SERVICE_POWER
    {Page::Power,"Power",POCKET_OS_APP_POWER?"POWER":nullptr},
#endif
#if POCKET_OS_APP_REGISTRY
    {Page::Registry,"Registry","REGISTRY"},
#endif
#if POCKET_OS_SERVICE_LOGGING
    {Page::Log,"Log",POCKET_OS_APP_LOG?"LOG":nullptr},
#endif
#if POCKET_OS_APP_PERF
    {Page::Perf,"Performance","PERF"},
#endif
};
constexpr int page_count=sizeof(pages)/sizeof(pages[0]);
uint8_t* state(PocketOSAppContext& c){return static_cast<uint8_t*>(c.private_memory(1));}
int page(PocketOSAppContext& c){auto* p=state(c);return p&&*p<page_count?*p:0;}
void init(PocketOSAppContext& c){if(auto* p=state(c))*p=0;}
void move(PocketOSAppContext& c,int step){if(auto* p=state(c))*p=static_cast<uint8_t>((page(c)+step+page_count)%page_count);c.invalidate();}

void label(PocketOSAppContext& c,pocketos_system::Rect box,const char* text,int height,uint16_t color) {
    if(box.w<=0||box.h<=0||height<=0)return;
    if(height>box.h)height=box.h;
    char fitted[96];snprintf(fitted,sizeof(fitted),"%s",text?text:"");
    size_t n=strlen(fitted);
    while(n&&c.text_width_at_height(fitted,PocketOSTextSize::Normal,height)>box.w)fitted[--n]=0;
    c.text_at_height(box.x+(box.w-c.text_width_at_height(fitted,PocketOSTextSize::Normal,height))/2,
        box.y+(box.h-height)/2,PocketOSTextSize::Normal,height,color,fitted);
}
void button(PocketOSAppContext& c,pocketos_system::Rect box,const char* text,int height,bool active) {
    if(box.w<=0||box.h<=0)return;
    c.fill_rect(box.x,box.y,box.w,box.h,4,c.theme_color(active?PocketOSThemeColor::Accent: PocketOSThemeColor::Surface));
    label(c,box,text,height,active?0xFFFF:c.theme_color(PocketOSThemeColor::TextMuted));
}
void update(PocketOSAppContext& c) {
    const pocketos_system::Layout layout(c.width(),c.height());
    const auto& t=layout.tokens;const int index=page(c);
    const auto& entry=pages[index];
    c.clear(c.theme_color(PocketOSThemeColor::Background));
    char heading[40];snprintf(heading,sizeof(heading),"%s  %d/%d",entry.title,index+1,page_count);
    label(c,layout.header,heading,t.large_font,c.theme_color(PocketOSThemeColor::Text));
    char lines[3][96]={};
    auto metric=[&](int row,const char* title,const char* group,const char* key,const char* unit=""){
        const int value=c.service_int(group,key,-1);
        if(value<0)snprintf(lines[row],sizeof(lines[row]),"%s: --",title);
        else snprintf(lines[row],sizeof(lines[row]),"%s: %d%s",title,value,unit);
    };
    switch(entry.page){
        case Page::Overview:
            metric(0,"Drivers","SYSINFO","driver_count");
            metric(1,"Services","SYSINFO","service_count");
            metric(2,"Apps","SYSINFO","app_count");
            break;
        case Page::Memory:
            metric(0,"Core state","SYSINFO","state_bytes"," B");
            metric(1,"Capacity","SYSINFO","state_capacity"," B");
            metric(2,"Framebuffer","SYSINFO","framebuffer_bytes"," B");
            break;
        case Page::Storage:
            snprintf(lines[0],sizeof(lines[0]),"Media: %s",c.service_bool("STORAGE","ready")?"Ready":"Unavailable");
            if(c.service_int("STORAGE","mb")>0)metric(1,"Capacity","STORAGE","mb"," MB");
            else snprintf(lines[1],sizeof(lines[1]),"Capacity: not reported");
            break;
        case Page::Power:
            if(c.service_bool("POWER","ready")){metric(0,"Battery","POWER","percent","%");metric(1,"Voltage","POWER","mv"," mV");}
            else snprintf(lines[0],sizeof(lines[0]),"Power data unavailable");
            snprintf(lines[2],sizeof(lines[2]),"%s",c.service_bool("POWER","charging")?"Charging":"");
            break;
        case Page::Registry:
            metric(0,"Entries","SYSREG","count");
            snprintf(lines[1],sizeof(lines[1]),"%s",c.service_string("SYSREG","row0_path",""));
            metric(2,"Rejected writes","SYSINFO","registry_rejected");
            break;
        case Page::Log:
            metric(0,"Records","LOG","count");
            snprintf(lines[1],sizeof(lines[1]),"%s",c.service_string("LOG","view0",""));
            snprintf(lines[2],sizeof(lines[2]),"%s",c.service_string("LOG","view1",""));
            break;
        case Page::Perf:
            metric(0,"Target","SYSINFO","target_fps"," FPS");
            metric(1,"Draw","SYSINFO","draw_us"," us");
            metric(2,"Loop","SYSINFO","loop_us"," us");
            break;
    }
    for(int i=0;i<3;++i){
        auto row=layout.body;row.h/=3;row.y+=i*row.h;
        label(c,row,lines[i],t.normal_font,c.theme_color(PocketOSThemeColor::Text));
    }
    button(c,layout.previous,"<",t.normal_font,true);
    button(c,layout.details,"Details",t.small_font,entry.detail!=nullptr);
    button(c,layout.next,">",t.normal_font,true);
}
bool event(PocketOSAppContext& c,const PocketOSEvent& e) {
    if(e.type==PocketOSEventType::SwipeLeft||e.type==PocketOSEventType::KeyRight||e.type==PocketOSEventType::KeyNextPage){move(c,1);return true;}
    if(e.type==PocketOSEventType::SwipeRight||e.type==PocketOSEventType::KeyLeft||e.type==PocketOSEventType::KeyPreviousPage){move(c,-1);return true;}
    const pocketos_system::Layout layout(c.width(),c.height());
    if(e.type==PocketOSEventType::Tap){
        if(layout.previous.contains(e.x,e.y)){move(c,-1);return true;}
        if(layout.next.contains(e.x,e.y)){move(c,1);return true;}
        if(!layout.details.contains(e.x,e.y))return false;
    }else if(e.type!=PocketOSEventType::KeyActivate)return false;
    const auto* id=pages[page(c)].detail;
    return id&&c.launch_app(id);
}
}
PocketOSApp pocket_os_system_app() {
    return pocketos_app::make_descriptor("SYSTEM","System diagnostics",pocket_os_app_icon("SYSTEM"),
        init,update,nullptr,event,nullptr,0,nullptr,0,0x532f,true);
}
#endif
