#include "pocketos/internal.h"

namespace pocketos {

static void publish_video_state(ServiceContext& c) {
    c.push("ready",PocketOSValue::boolean(c.driver_bool("VIDEO","ready")));
    c.push("width",PocketOSValue::integer(c.driver_int("VIDEO","width")));
    c.push("height",PocketOSValue::integer(c.driver_int("VIDEO","height")));
    c.push("format",PocketOSValue::integer(c.driver_int("VIDEO","format",-1)));
    c.push("fps", PocketOSValue::real(c.driver_float("VIDEO", "fps")));
    c.push("frame_ms", PocketOSValue::real(c.driver_float("VIDEO", "frame_ms")));
}

bool service_video_init(ServiceContext& c) {
    publish_video_state(c);
    c.push("brightness", PocketOSValue::integer(
        c.driver_int("VIDEO", "brightness", 80)));
    c.push("orientation", PocketOSValue::integer(
        c.driver_int("VIDEO", "orientation", 0)));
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
    const int requested_orientation = s->service_registry.get_int(
        "/VIDEO/orientation", c.driver_int("VIDEO", "orientation", 0));
    const int orientation = requested_orientation == 90 ||
        requested_orientation == 180 || requested_orientation == 270
        ? requested_orientation : 0;
    c.driver_push("VIDEO", "orientation", PocketOSValue::integer(orientation));
    c.push("orientation", PocketOSValue::integer(orientation));
}

} // namespace pocketos
