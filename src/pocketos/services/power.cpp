#include "pocketos/internal.h"
namespace pocketos {bool service_power_init(ServiceContext&){return true;}void service_power_update(ServiceContext&c){c.push("percent",PocketOSValue::integer(c.driver_int("SENSORS","percent")));c.push("mv",PocketOSValue::integer(c.driver_int("SENSORS","mv")));c.push("charging",PocketOSValue::boolean(c.driver_bool("SENSORS","charging")));}}
