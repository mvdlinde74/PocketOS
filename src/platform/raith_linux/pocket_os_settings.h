#pragma once
#include "../raith_null/pocket_os_settings.h"
#undef POCKET_OS_TARGET_NAME
#define POCKET_OS_TARGET_NAME "raith_linux"
#define POCKET_OS_APP_RIDDIM 1
#define POCKET_OS_APP_SPECTACLE 1

// Keep all nine visible vector icon masks on hosted desktop targets.
#define POCKETOS_LAUNCHER_ICON_CACHE_SLOTS 9
