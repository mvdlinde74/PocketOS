#include "apps/app_support.h"
#include "apps/domotica/runtime.h"

#if POCKET_OS_APP_DOMOTICA

namespace {
using namespace pocketos_app;

constexpr uint16_t DOMOTICA_ACCENT = 0xFD20;
static const char* DOMOTICA_LABELS[] = {"Uit", "Alles Aan", "Gezellig", "Pauper"};
static const char* DOMOTICA_URLS[] = {POCKETOS_DOMOTICA_OFF_URL,
    POCKETOS_DOMOTICA_FULL_URL, POCKETOS_DOMOTICA_COZY_URL,
    POCKETOS_DOMOTICA_PAUPER_URL};
static int DOMOTICA_SELECTED = -1;
#if POCKET_OS_WEB_NETWORK
static int DOMOTICA_PENDING=-1;
static void domotica_poll(PocketOSAppContext& c){
    if(DOMOTICA_PENDING<0)return;
    char response[96];const int i=DOMOTICA_PENDING;
    const int status=c.http_get(DOMOTICA_URLS[i],response,sizeof(response));
    if(status==-2)return;
    DOMOTICA_PENDING=-1;
    if(status>=200&&status<300)DOMOTICA_SELECTED=i;
    char message[48];snprintf(message,sizeof(message),"%s: HTTP %d",DOMOTICA_LABELS[i],status);
    c.alert("DOMOTICA",message,2500,status>=200&&status<300?DOMOTICA_ACCENT:c.rgb565(220,60,55));
    c.invalidate();
}
#endif
static void domotica_update(PocketOSAppContext& c) {
    c.gui_page("DOMOTICA", "LIGHTS");
#if POCKET_OS_WEB_NETWORK
    domotica_poll(c);
#endif
    for (int i = 0; i < 4; ++i) {
        const int x = 18 + (i % 2) * ((c.width() - 54) / 2 + 18);
        const int y = 92 + (i / 2) * 126;
        c.gui_button(x, y, (c.width() - 54) / 2, 92, DOMOTICA_LABELS[i],
                     false, DOMOTICA_SELECTED == i);
    }
    c.center_text("HTTP GET", 366, PocketOSTextSize::Small,
                  c.theme_color(STD0));
}
static bool domotica_event(PocketOSAppContext& c,const PocketOSEvent&e) {
    if (e.type != PocketOSEventType::Tap || e.y < 82 || e.y >= 344) return false;
    const int index = ((e.y - 82) / 126) * 2 + (e.x >= c.width()/2 ? 1 : 0);
    if (index < 0 || index >= 4) return false;
    if (!DOMOTICA_URLS[index][0]) {
        c.alert("DOMOTICA", "Endpoint not configured", 2500, c.rgb565(220,60,55));
        c.invalidate();
        return true;
    }
#if POCKET_OS_WEB_NETWORK
    if(DOMOTICA_PENDING<0){DOMOTICA_PENDING=index;domotica_poll(c);}
    return true;
#endif
    char response[96];
    const int status = c.http_get(DOMOTICA_URLS[index], response, sizeof(response));
    if (status >= 200 && status < 300) DOMOTICA_SELECTED = index;
    char message[48];
    snprintf(message, sizeof(message), "%s: HTTP %d", DOMOTICA_LABELS[index], status);
    c.alert("DOMOTICA", message, 2500, status >= 200 && status < 300
        ? DOMOTICA_ACCENT : c.rgb565(220,60,55));
    c.invalidate();
    return true;
}

} // namespace

PocketOSApp pocket_os_domotica_app() {
    return pocketos_app::make_descriptor("DOMOTICA", "Four-scene home lighting", pocket_os_app_icon("DOMOTICA"),
     nullptr, domotica_update, nullptr, domotica_event, nullptr, 0, nullptr, 0,
     DOMOTICA_ACCENT, false, false, PocketOSPermissionNetwork);
}
#endif
