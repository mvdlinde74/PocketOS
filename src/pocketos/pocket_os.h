#pragma once

#include <stddef.h>
#include <stdint.h>

#include "pocketos/platform.h"
#include "pocketos/app.h"
#include "pocketos/repl.h"

class PocketOS {
public:
    explicit PocketOS(PocketOSPlatform platform);
    ~PocketOS();
    PocketOS(const PocketOS&) = delete;
    PocketOS& operator=(const PocketOS&) = delete;

    bool init();
    void loop();
    void invalidate();
    void log_info(const char* source,const char* message);

    // Internal ABI used by the implementation translation units. Apps cannot
    // access this because they include app.h, not this header.
    struct State;
    static constexpr size_t STATE_STORAGE_BYTES = 73728;
    alignas(max_align_t) uint8_t state_storage_[STATE_STORAGE_BYTES] = {};
    State* state_ = nullptr;
    PocketOSPlatform platform_;

    bool app_service_get(const char* service,const char* key,PocketOSValue& out) const;
    void app_service_set(const char* service,const char* key,const PocketOSValue& value);
    uint32_t clock_millis() const;
    uint32_t clock_micros() const;

    uint16_t theme_color(int slot) const;
    uint16_t rgb565(uint8_t r,uint8_t g,uint8_t b) const;
    void app_beep(int hz,int duration_ms);
    void app_alert(const char* source,const char* title,const char* message,uint32_t duration_ms,uint16_t accent);
    void app_animate(float* property,float target,uint32_t duration_ms,uint32_t delay_ms=0);
    bool app_launch(const char* app_id);
    void app_restart();
    void set_target_fps(int fps);
    void set_animations_enabled(bool enabled);
    int target_fps() const;
    bool animations_enabled() const;
};
