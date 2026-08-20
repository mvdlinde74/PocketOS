#pragma once

// PocketOS target settings: waveshare_esp32s3_1_8_superamoled
// 1 = compiled/registered in this target, 0 = omitted from the OS image.

// Drivers
#define POCKET_OS_DRIVER_VIDEO 1
#define POCKET_OS_DRIVER_AUDIO 1
#define POCKET_OS_DRIVER_INPUT 1
#define POCKET_OS_DRIVER_SENSORS 1
#define POCKET_OS_DRIVER_STORAGE 1
#define POCKET_OS_DRIVER_NETWORK 1
#define POCKET_OS_DRIVER_SERIAL 1

// Services
#define POCKET_OS_SERVICE_VIDEO 1
#define POCKET_OS_SERVICE_DATETIME 1
#define POCKET_OS_SERVICE_ORIENTATION 1
#define POCKET_OS_SERVICE_POWER 1
#define POCKET_OS_SERVICE_STORAGE 1
#define POCKET_OS_SERVICE_NETWORK 1
#define POCKET_OS_SERVICE_AUDIO 1
#define POCKET_OS_SERVICE_THEME 1
#define POCKET_OS_SERVICE_LOGGING 1

// Default apps
#define POCKET_OS_APP_VIDEO 1
#define POCKET_OS_APP_TIME 0
#define POCKET_OS_APP_LEVEL 0
#define POCKET_OS_APP_POWER 0
#define POCKET_OS_APP_AIR 0
#define POCKET_OS_APP_PERF 0
#define POCKET_OS_APP_REGISTRY 0
#define POCKET_OS_APP_LOG 0
#define POCKET_OS_APP_APPMGR 0
#define POCKET_OS_APP_THEME 0
#define POCKET_OS_APP_HELLO 0

// Target identity (documentation/diagnostics only).
#define POCKET_OS_TARGET_NAME "waveshare_esp32s3_1_8_superamoled"
