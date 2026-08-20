#include "pocketos/internal.h"
namespace pocketos {bool service_storage_init(ServiceContext&){return true;}void service_storage_update(ServiceContext&c){c.push("ready",PocketOSValue::boolean(c.driver_bool("STORAGE","ready")));c.push("mb",PocketOSValue::integer(c.driver_int("STORAGE","mb")));}}
