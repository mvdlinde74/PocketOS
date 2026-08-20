#include "pocketos/internal.h"

namespace {

constexpr float RADIANS_TO_DEGREES = 57.2957795f;
constexpr float MIN_ORIENTATION_GRAVITY = 0.35f;
constexpr float ORIENTATION_HYSTERESIS = 1.15f;

} // namespace

namespace pocketos {

bool service_orientation_init(ServiceContext& c) {
    c.push("ax", PocketOSValue::real(0.0f));
    c.push("ay", PocketOSValue::real(0.0f));
    c.push("az", PocketOSValue::real(1.0f));
    c.push("gx", PocketOSValue::real(0.0f));
    c.push("gy", PocketOSValue::real(0.0f));
    c.push("gz", PocketOSValue::real(0.0f));
    c.push("roll", PocketOSValue::real(0.0f));
    c.push("pitch", PocketOSValue::real(0.0f));
    c.push("landscape", PocketOSValue::boolean(false));
    c.push("mode", PocketOSValue::string("PORTRAIT"));
    c.push("locked", PocketOSValue::boolean(false));
    return true;
}

void service_orientation_update(ServiceContext& c) {
    const float ax = c.driver_float("SENSORS", "ax");
    const float ay = c.driver_float("SENSORS", "ay");
    const float az = c.driver_float("SENSORS", "az", 1.0f);
    const float gx = c.driver_float("SENSORS", "gx");
    const float gy = c.driver_float("SENSORS", "gy");
    const float gz = c.driver_float("SENSORS", "gz");
    auto* state = S(c.os());
    const bool locked = state->service_registry.get_bool("/ORIENT/locked");
    bool landscape = state->service_registry.get_bool(
        "/ORIENT/landscape");

    if (!locked) {
        const float abs_x = fabsf(ax);
        const float abs_y = fabsf(ay);
        if (abs_x >= MIN_ORIENTATION_GRAVITY &&
            abs_x > abs_y * ORIENTATION_HYSTERESIS) {
            landscape = true;
        } else if (abs_y >= MIN_ORIENTATION_GRAVITY &&
                   abs_y > abs_x * ORIENTATION_HYSTERESIS) {
            landscape = false;
        }
    }

    c.push("ax", PocketOSValue::real(ax));
    c.push("ay", PocketOSValue::real(ay));
    c.push("az", PocketOSValue::real(az));
    c.push("gx", PocketOSValue::real(gx));
    c.push("gy", PocketOSValue::real(gy));
    c.push("gz", PocketOSValue::real(gz));
    c.push("roll", PocketOSValue::real(
        atan2f(ay, az) * RADIANS_TO_DEGREES));
    c.push("pitch", PocketOSValue::real(
        atan2f(-ax, sqrtf(ay * ay + az * az)) * RADIANS_TO_DEGREES));
    c.push("landscape", PocketOSValue::boolean(landscape));
    c.push("mode", PocketOSValue::string(
        landscape ? "LANDSCAPE" : "PORTRAIT"));
    c.push("locked", PocketOSValue::boolean(locked));
}

} // namespace pocketos
