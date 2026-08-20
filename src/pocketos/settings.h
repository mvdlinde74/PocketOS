#pragma once

// ============================================================================
// PocketOS target configuration bridge
// ============================================================================
// Every build target contributes exactly one pocket_os_settings.h through its
// include path.  Core, drivers, services and apps consume only these feature
// switches; they never need to know which concrete platform is selected.
// ============================================================================

#include "pocket_os_settings.h"

// Drivers --------------------------------------------------------------------
#ifndef POCKET_OS_DRIVER_VIDEO
#define POCKET_OS_DRIVER_VIDEO 0
#endif
#ifndef POCKET_OS_DRIVER_AUDIO
#define POCKET_OS_DRIVER_AUDIO 0
#endif
#ifndef POCKET_OS_DRIVER_INPUT
#define POCKET_OS_DRIVER_INPUT 0
#endif
#ifndef POCKET_OS_DRIVER_SENSORS
#define POCKET_OS_DRIVER_SENSORS 0
#endif
#ifndef POCKET_OS_DRIVER_STORAGE
#define POCKET_OS_DRIVER_STORAGE 0
#endif
#ifndef POCKET_OS_DRIVER_NETWORK
#define POCKET_OS_DRIVER_NETWORK 0
#endif
#ifndef POCKET_OS_DRIVER_SERIAL
#define POCKET_OS_DRIVER_SERIAL 0
#endif

// Services -------------------------------------------------------------------
#ifndef POCKET_OS_SERVICE_VIDEO
#define POCKET_OS_SERVICE_VIDEO 0
#endif
#ifndef POCKET_OS_SERVICE_DATETIME
#define POCKET_OS_SERVICE_DATETIME 0
#endif
#ifndef POCKET_OS_SERVICE_ORIENTATION
#define POCKET_OS_SERVICE_ORIENTATION 0
#endif
#ifndef POCKET_OS_SERVICE_POWER
#define POCKET_OS_SERVICE_POWER 0
#endif
#ifndef POCKET_OS_SERVICE_STORAGE
#define POCKET_OS_SERVICE_STORAGE 0
#endif
#ifndef POCKET_OS_SERVICE_NETWORK
#define POCKET_OS_SERVICE_NETWORK 0
#endif
#ifndef POCKET_OS_SERVICE_AUDIO
#define POCKET_OS_SERVICE_AUDIO 0
#endif
#ifndef POCKET_OS_SERVICE_THEME
#define POCKET_OS_SERVICE_THEME 0
#endif
#ifndef POCKET_OS_SERVICE_LOGGING
#define POCKET_OS_SERVICE_LOGGING 0
#endif
#ifndef POCKET_OS_SERVICE_INPUT
#define POCKET_OS_SERVICE_INPUT 0
#endif

// Default applications -------------------------------------------------------
// A future screenshot/PPM target can set every app to 0 except the single app
// it wants to render.  The app ABI and the large default-app source file do not
// need to change.
#ifndef POCKET_OS_APP_LAUNCHER
#define POCKET_OS_APP_LAUNCHER 0
#endif
#ifndef POCKET_OS_APP_VIDEO
#define POCKET_OS_APP_VIDEO 0
#endif
#ifndef POCKET_OS_APP_TIME
#define POCKET_OS_APP_TIME 0
#endif
#ifndef POCKET_OS_APP_LEVEL
#define POCKET_OS_APP_LEVEL 0
#endif
#ifndef POCKET_OS_APP_GYROACCEL
#define POCKET_OS_APP_GYROACCEL 0
#endif
#ifndef POCKET_OS_APP_ORIENTATION
#define POCKET_OS_APP_ORIENTATION 0
#endif
#ifndef POCKET_OS_APP_POWER
#define POCKET_OS_APP_POWER 0
#endif
#ifndef POCKET_OS_APP_AIR
#define POCKET_OS_APP_AIR 0
#endif
#ifndef POCKET_OS_APP_PERF
#define POCKET_OS_APP_PERF 0
#endif
#ifndef POCKET_OS_APP_REGISTRY
#define POCKET_OS_APP_REGISTRY 0
#endif
#ifndef POCKET_OS_APP_LOG
#define POCKET_OS_APP_LOG 0
#endif
#ifndef POCKET_OS_APP_APPMGR
#define POCKET_OS_APP_APPMGR 0
#endif
#ifndef POCKET_OS_APP_THEME
#define POCKET_OS_APP_THEME 0
#endif
#ifndef POCKET_OS_APP_ANIMATION
#define POCKET_OS_APP_ANIMATION 0
#endif
#ifndef POCKET_OS_APP_FOUNTAIN
#define POCKET_OS_APP_FOUNTAIN 0
#endif
#ifndef POCKET_OS_APP_REPL
#define POCKET_OS_APP_REPL 0
#endif
#ifndef POCKET_OS_APP_HELLO
#define POCKET_OS_APP_HELLO 0
#endif
#ifndef POCKET_OS_APP_CORE
#define POCKET_OS_APP_CORE 0
#endif
#ifndef POCKET_OS_APP_INPUT
#define POCKET_OS_APP_INPUT 0
#endif
#ifndef POCKET_OS_APP_AUDIO
#define POCKET_OS_APP_AUDIO 0
#endif
#ifndef POCKET_OS_APP_STORAGE
#define POCKET_OS_APP_STORAGE 0
#endif

#define POCKET_OS_HAS_APPS (POCKET_OS_APP_LAUNCHER || POCKET_OS_APP_CORE || \
      POCKET_OS_APP_VIDEO || POCKET_OS_APP_INPUT || POCKET_OS_APP_AUDIO || \
      POCKET_OS_APP_STORAGE || POCKET_OS_APP_TIME || POCKET_OS_APP_LEVEL || \
      POCKET_OS_APP_GYROACCEL || POCKET_OS_APP_ORIENTATION || POCKET_OS_APP_POWER || \
      POCKET_OS_APP_AIR || POCKET_OS_APP_PERF || POCKET_OS_APP_REGISTRY || \
      POCKET_OS_APP_LOG || POCKET_OS_APP_APPMGR || POCKET_OS_APP_THEME || \
      POCKET_OS_APP_ANIMATION || POCKET_OS_APP_FOUNTAIN || \
      POCKET_OS_APP_REPL || POCKET_OS_APP_HELLO)

#if POCKET_OS_APP_VIDEO && !POCKET_OS_SERVICE_VIDEO
#error "POCKET_OS_APP_VIDEO requires POCKET_OS_SERVICE_VIDEO"
#endif

#if POCKET_OS_APP_VIDEO && !POCKET_OS_SERVICE_THEME
#error "POCKET_OS_APP_VIDEO quick actions require POCKET_OS_SERVICE_THEME"
#endif

#if POCKET_OS_APP_TIME && !POCKET_OS_SERVICE_DATETIME
#error "POCKET_OS_APP_TIME requires POCKET_OS_SERVICE_DATETIME"
#endif

#if POCKET_OS_APP_LEVEL && !POCKET_OS_SERVICE_ORIENTATION
#error "POCKET_OS_APP_LEVEL requires POCKET_OS_SERVICE_ORIENTATION"
#endif

#if (POCKET_OS_APP_GYROACCEL || POCKET_OS_APP_ORIENTATION) && \
    !POCKET_OS_SERVICE_ORIENTATION
#error "GYROACCEL and ORIENTATION apps require POCKET_OS_SERVICE_ORIENTATION"
#endif

#if POCKET_OS_APP_POWER && !POCKET_OS_SERVICE_POWER
#error "POCKET_OS_APP_POWER requires POCKET_OS_SERVICE_POWER"
#endif

#if POCKET_OS_APP_AIR && !POCKET_OS_SERVICE_NETWORK
#error "POCKET_OS_APP_AIR requires POCKET_OS_SERVICE_NETWORK"
#endif

#if POCKET_OS_APP_LOG && !POCKET_OS_SERVICE_LOGGING
#error "POCKET_OS_APP_LOG requires POCKET_OS_SERVICE_LOGGING"
#endif

#if POCKET_OS_APP_THEME && !POCKET_OS_SERVICE_THEME
#error "POCKET_OS_APP_THEME requires POCKET_OS_SERVICE_THEME"
#endif

#if POCKET_OS_APP_INPUT && !POCKET_OS_SERVICE_INPUT
#error "POCKET_OS_APP_INPUT requires POCKET_OS_SERVICE_INPUT"
#endif

#if POCKET_OS_APP_AUDIO && !POCKET_OS_SERVICE_AUDIO
#error "POCKET_OS_APP_AUDIO requires POCKET_OS_SERVICE_AUDIO"
#endif

#if POCKET_OS_APP_STORAGE && !POCKET_OS_SERVICE_STORAGE
#error "POCKET_OS_APP_STORAGE requires POCKET_OS_SERVICE_STORAGE"
#endif

#if POCKET_OS_SERVICE_VIDEO && !POCKET_OS_DRIVER_VIDEO
#error "POCKET_OS_SERVICE_VIDEO requires POCKET_OS_DRIVER_VIDEO"
#endif

#if (POCKET_OS_SERVICE_DATETIME || POCKET_OS_SERVICE_ORIENTATION || \
     POCKET_OS_SERVICE_POWER) && !POCKET_OS_DRIVER_SENSORS
#error "DATETIME, ORIENTATION and POWER services require POCKET_OS_DRIVER_SENSORS"
#endif

#if POCKET_OS_SERVICE_STORAGE && !POCKET_OS_DRIVER_STORAGE
#error "POCKET_OS_SERVICE_STORAGE requires POCKET_OS_DRIVER_STORAGE"
#endif

#if POCKET_OS_SERVICE_NETWORK && !POCKET_OS_DRIVER_NETWORK
#error "POCKET_OS_SERVICE_NETWORK requires POCKET_OS_DRIVER_NETWORK"
#endif

#if POCKET_OS_SERVICE_AUDIO && !POCKET_OS_DRIVER_AUDIO
#error "POCKET_OS_SERVICE_AUDIO requires POCKET_OS_DRIVER_AUDIO"
#endif

#if POCKET_OS_SERVICE_INPUT && !POCKET_OS_DRIVER_INPUT
#error "POCKET_OS_SERVICE_INPUT requires POCKET_OS_DRIVER_INPUT"
#endif
