#include "apps/app_support.h"
#include "apps/app_store/runtime.h"

#if POCKET_OS_APP_APPSTORE

namespace {
using namespace pocketos_app;

constexpr uint16_t APPSTORE_ACCENT = 0x36D1;
static char APPSTORE_STATUS[64] = "Ready";
#if POCKET_OS_WEB_NETWORK
static bool APPSTORE_PENDING=false;
static void appstore_poll(PocketOSAppContext& c){
    if(!APPSTORE_PENDING)return;
    char package[POCKETOS_POS_MAX_BYTES+2]={};
    const int status=c.http_get(POCKETOS_APP_SERVER_URL "/hello.pos",package,sizeof(package));
    if(status==-2)return;
    APPSTORE_PENDING=false;
    const size_t size=strlen(package);
    if(status>=200&&status<300&&size>0&&size<=POCKETOS_POS_MAX_BYTES&&c.write_file("apps/hello.pos",package,size))snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Installed hello.pos");
    else snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Install failed (%d)",status);
    c.invalidate();
}
#endif
static void appstore_update(PocketOSAppContext& c) {
    c.gui_page("APP STORE", POCKETOS_APP_SERVER_URL);
#if POCKET_OS_WEB_NETWORK
    appstore_poll(c);
#endif
    c.gui_panel(18, 86, c.width()-36, 104, 22, true);
    c.center_text(APPSTORE_STATUS, 120, PocketOSTextSize::Small,
                  c.theme_color(STD1));
    c.gui_button(34, 222, c.width()-68, 58, "FETCH HELLO", false, false);
    c.gui_button(34, 302, c.width()-68, 58, "RUN FROM SD", false, true);
}
static bool appstore_event(PocketOSAppContext& c,const PocketOSEvent&e) {
    if (e.type != PocketOSEventType::Tap) return false;
    if (e.y >= 210 && e.y < 292) {
#if POCKET_OS_WEB_NETWORK
        if(!APPSTORE_PENDING){APPSTORE_PENDING=true;snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Fetching...");appstore_poll(c);}
        return true;
#endif
        char url[160];char package[POCKETOS_POS_MAX_BYTES+2]={};
        snprintf(url,sizeof(url),"%s/hello.pos",POCKETOS_APP_SERVER_URL);
        const int status=c.http_get(url,package,sizeof(package));
        const size_t package_size=strlen(package);
        if(status>=200&&status<300&&package_size<=POCKETOS_POS_MAX_BYTES&&
           c.write_file("apps/hello.pos",package,package_size)){
            snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Installed hello.pos");
        } else snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Install failed (%d)",status);
        c.invalidate();return true;
    }
    if (e.y >= 292 && e.y < 380) {
        char package[POCKETOS_POS_MAX_BYTES+1];size_t size=0;
        if(c.read_file("apps/hello.pos",package,sizeof(package)-1,size)){
            package[size]=0;
        }
        // .pos is a bounded graphics/GUI script package, not a native app.
        if(size&&c.run_package(package,size)){snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"Ran hello.pos");}
        else snprintf(APPSTORE_STATUS,sizeof(APPSTORE_STATUS),"No installed app");
        c.invalidate();return true;
    }
    return false;
}

} // namespace

PocketOSApp pocket_os_app_store_app() {
    return pocketos_app::make_descriptor("APPSTORE", "Fetch bounded .pos script packages", pocket_os_app_icon("APPSTORE"),
     nullptr, appstore_update, nullptr, appstore_event, nullptr, 0, nullptr, 0,
     APPSTORE_ACCENT, false, false, PocketOSPermissionNetwork |
     PocketOSPermissionStorageRead | PocketOSPermissionStorageWrite);
}
#endif
