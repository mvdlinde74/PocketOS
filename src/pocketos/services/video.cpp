#include "pocketos/internal.h"

namespace pocketos {

static void publish_video_state(ServiceContext& c) {
    c.push("fps", PocketOSValue::real(c.driver_float("VIDEO", "fps")));
    c.push("frame_ms", PocketOSValue::real(c.driver_float("VIDEO", "frame_ms")));
}

bool service_video_init(ServiceContext& c) {
    publish_video_state(c);
    c.push("brightness", PocketOSValue::integer(
        c.driver_int("VIDEO", "brightness", 80)));
    return c.driver_bool("VIDEO", "ready");
}

void service_video_update(ServiceContext& c) {
    publish_video_state(c);
    auto* s = S(c.os());
    const int brightness = clamp_int(
        s->service_registry.get_int("/VIDEO/brightness",
                                    c.driver_int("VIDEO", "brightness", 80)),
        5, 100);
    c.driver_push("VIDEO", "brightness", PocketOSValue::integer(brightness));
    c.push("brightness", PocketOSValue::integer(brightness));
}

} // namespace pocketos
