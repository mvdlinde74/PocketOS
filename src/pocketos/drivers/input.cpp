#include "pocketos/internal.h"
namespace pocketos {
bool driver_input_init(DriverContext&c){c.push("touch_ready",PocketOSValue::boolean(c.hw().touch_ready));c.push("buttons_ready",PocketOSValue::boolean(c.hw().buttons_ready));return true;}
void driver_input_update(DriverContext&c){c.push("touching",PocketOSValue::boolean(c.hw().touching));c.push("x",PocketOSValue::integer(c.hw().touch_x));c.push("y",PocketOSValue::integer(c.hw().touch_y));c.push("left_count",PocketOSValue::integer((int)c.hw().button_left_count));c.push("right_count",PocketOSValue::integer((int)c.hw().button_right_count));}
}
