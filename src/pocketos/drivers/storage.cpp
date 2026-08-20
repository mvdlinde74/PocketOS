#include "pocketos/internal.h"
namespace pocketos {bool driver_storage_init(DriverContext&c){c.push("ready",PocketOSValue::boolean(c.hw().storage_ready));return true;}void driver_storage_update(DriverContext&c){c.push("ready",PocketOSValue::boolean(c.hw().storage_ready));c.push("mb",PocketOSValue::integer((int)c.hw().storage_mb));}}
