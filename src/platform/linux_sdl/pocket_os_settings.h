#pragma once

// ============================================================================
// PocketOS target settings: linux_sdl
// ============================================================================
// Desktop simulator for the current single-application VIDEO image.
// ============================================================================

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

// Default applications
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

#define POCKET_OS_TARGET_NAME "linux_sdl"
