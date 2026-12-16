#pragma once
#include <android/native_window.h>
#include "framebuffer.h"

namespace pocketos_android {
// Caller owns a window reference throughout this operation.
// Invoke from the rendering thread, not concurrently with surface teardown.
inline bool present(ANativeWindow* window, const uint16_t* pixels,
                    int width, int height, int stride) {
    if (!window || !pixels || width <= 0 || height <= 0 || stride < width)
        return false;
    if (ANativeWindow_getWidth(window) != width ||
        ANativeWindow_getHeight(window) != height ||
        ANativeWindow_getFormat(window) != WINDOW_FORMAT_RGB_565) {
        if (ANativeWindow_setBuffersGeometry(window, width, height,
                                            WINDOW_FORMAT_RGB_565) != 0)
            return false;
    }
    ANativeWindow_Buffer buffer{};
    if (ANativeWindow_lock(window, &buffer, nullptr) != 0) return false;
    const bool copied = buffer.format == WINDOW_FORMAT_RGB_565 &&
        buffer.width == width && buffer.height == height &&
        copy_rgb565(static_cast<uint16_t*>(buffer.bits), width, height,
                    buffer.stride, pixels, stride);
    const int posted = ANativeWindow_unlockAndPost(window);
    return copied && posted == 0;
}
}
