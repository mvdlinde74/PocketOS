#pragma once

#include <stddef.h>
#include <stdint.h>

#include "abi/application.h"

enum class PocketOSAppBackend : uint8_t { Native, PosPackage };

struct PocketOSAppInstance;
using PocketOSRuntimeInit = bool (*)(PocketOSAppInstance&, PocketOSApplicationAbi&);
using PocketOSRuntimeTick = bool (*)(PocketOSAppInstance&, PocketOSApplicationAbi&);
using PocketOSRuntimeEvent = bool (*)(PocketOSAppInstance&, PocketOSApplicationAbi&,
                                      const PocketOSAbiEvent&);
using PocketOSRuntimeExit = void (*)(PocketOSAppInstance&, PocketOSApplicationAbi&);

struct PocketOSAppInstance {
    uint32_t struct_size = sizeof(PocketOSAppInstance);
    PocketOSAppBackend backend = PocketOSAppBackend::Native;
    const void* definition = nullptr;
    size_t definition_size = 0;
    void* state = nullptr;
    PocketOSRuntimeInit init = nullptr;
    PocketOSRuntimeTick tick = nullptr;
    PocketOSRuntimeEvent event = nullptr;
    PocketOSRuntimeExit exit = nullptr;
};

inline bool pocket_os_runtime_valid(const PocketOSAppInstance& instance) {
    return instance.struct_size >= sizeof(PocketOSAppInstance) &&
           instance.definition != nullptr && instance.tick != nullptr &&
           (instance.backend != PocketOSAppBackend::PosPackage ||
            (instance.definition_size > 0 && instance.definition_size <= 768));
}
