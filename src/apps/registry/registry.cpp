#include "apps/list_state.h"
#include "apps/registry/runtime.h"

// ----------------------------------------------------------------------------
// REGISTRY
// ----------------------------------------------------------------------------
#if POCKET_OS_APP_REGISTRY
namespace {
using namespace pocketos_app;

constexpr uint16_t REGISTRY_ACCENT = 0x07FF;

static void registry_update(PocketOSAppContext& c) {
    ScopedListState list(c);
    const int count = c.service_int("SYSREG", "count");
    auto view = c.gui_list_begin(list.value, "REGISTRY", "SYSTEM", count, 76);
    if (count <= 0) return;

    c.service_set_int("SYSREG", "view_start", view.first);
    for (int i = view.first; i <= view.last; ++i) {
        const int row = i - view.first;
        char key[24];

        snprintf(key, sizeof(key), "row%d_path", row);
        const char* path = c.service_string("SYSREG", key, "");
        snprintf(key, sizeof(key), "row%d_group", row);
        const char* group = c.service_string("SYSREG", key, "");
        snprintf(key, sizeof(key), "row%d_value", row);
        const char* value = c.service_string("SYSREG", key, "");

        c.gui_list_item(view, i, path, group, value, false);
    }
    c.gui_list_end(view, list.value);
}

static bool registry_event(PocketOSAppContext& c, const PocketOSEvent& event) {
    ScopedListState list(c);
    return c.gui_list_event(list.value, event, c.service_int("SYSREG", "count"));
}

} // namespace

PocketOSApp pocket_os_registry_app() {
    return pocketos_app::make_descriptor("REGISTRY", "Registry inspector", pocket_os_app_icon("REGISTRY"), nullptr, registry_update,
     nullptr, registry_event, nullptr, 0, nullptr, 0, REGISTRY_ACCENT, false);
}
#endif
