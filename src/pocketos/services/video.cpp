#include "pocketos/internal.h"

namespace pocketos {

static void publish_video_state(ServiceContext& c) {
    c.push("fps", PocketOSValue::real(c.driver_float("VIDEO", "fps")));
    c.push("frame_ms", PocketOSValue::real(c.driver_float("VIDEO", "frame_ms")));
}

bool service_video_init(ServiceContext& c) {
    publish_video_state(c);
    return c.driver_bool("VIDEO", "ready");
}

void service_video_update(ServiceContext& c) {
    publish_video_state(c);
}

} // namespace pocketos
