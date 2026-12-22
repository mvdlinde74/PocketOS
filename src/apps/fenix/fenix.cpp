#include "apps/app_support.h"
#include "runtime.h"

#if POCKET_OS_APP_FENIX
#include "scene.h"
namespace {
float x=0.9f,y=3.14f/4.f;
uint32_t last=0;
bool paths=false;
void init(PocketOSAppContext& c){x=.9f;y=3.14f/4.f;last=c.millis();paths=false;}
void update(PocketOSAppContext& c){
    pocketos_fenix::Scene scene{c.width(),c.height(),x,y,paths};
    if(!c.draw_rgb565_frame(c.width(),c.height(),pocketos_fenix::render,&scene,true))return;
    const uint32_t now=c.millis(),elapsed=now-last;last=now;
    const float dt=float(elapsed>100?100:elapsed)*.001f;
    if(!paths){
        x+=1.1f*dt;y+=1.1f*dt;
        if(x>6.2831853f)x-=6.2831853f;
        if(y>6.2831853f)y-=6.2831853f;
    }
}
bool event(PocketOSAppContext&,const PocketOSEvent& e){
    if(e.type!=PocketOSEventType::Tap&&e.type!=PocketOSEventType::KeyActivate)return false;
    paths=!paths;
    return true;
}
}
PocketOSApp pocket_os_fenix_app(){
    return pocketos_app::make_descriptor("FENIX","Original crown cube / native graphics engines",
        pocket_os_app_icon("FENIX"),init,update,nullptr,event,nullptr,0,nullptr,0,0x8410,true,true);
}
#endif
