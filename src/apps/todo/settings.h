#pragma once

#define POCKET_OS_TODO_CATALOGUE_ENTRY                                      \
    {"TODO", "GTD inbox, today and waiting-for", pocket_os_app_icon("TODO"), \
     todo_init, todo_update, nullptr, todo_event, nullptr, 0, nullptr, 0,    \
     TODO_ACCENT, true, false,                                               \
     PocketOSPermissionStorageRead | PocketOSPermissionStorageWrite}
