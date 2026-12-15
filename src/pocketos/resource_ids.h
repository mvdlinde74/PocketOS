#pragma once
#include <stdint.h>

// PocketOS system resource IDs. The payloads of these four embedded entries
// are process-local immutable PocketOSImage, PocketOSFont or PocketOSAudioClip
// descriptors, respectively; they are not serialized asset formats.
enum class PocketOSResourceId : uint32_t
{
    Crown = 1,
    FontSmall = 2,
    FontNormal = 3,
    BootSound = 4
};
