#pragma once

#include "Resource.h"

class ResourceManager
{
public:
    virtual ~ResourceManager() = default;

    // Returns nullptr if the resource cannot be retrieved.
    // The manager owns the descriptor and payload.
    // Both remain valid and unchanged until the manager
    // is destroyed. Do not free them.
    // Retrieval may block. Callers must serialize retrieval
    // unless concurrent calls are explicitly supported.
    virtual const Resource* retrieve(uint32_t resource_id) = 0;
};
