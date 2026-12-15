#pragma once

#include <stdint.h>

struct Resource
{
    enum class Type : uint8_t
    {
        Binary  = 0,
        Image   = 1,
        Texture = 2,
        Vector  = 3,
        Font    = 4,
        Audio   = 5,
        Text    = 6
    };

    uint32_t id;
    Type type;
    uint32_t size;
    const void* data;
};
