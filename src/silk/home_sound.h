#pragma once

#include <stddef.h>
#include <stdint.h>

namespace pocketos {

// A short, original descending two-voice chime for the HOME action.
// Synthesize at compile time so dispatch needs no heap, DSP, libm or extra
// RAM working buffer. Static storage also outlives asynchronous PCM playback.
inline constexpr uint32_t home_sound_sample_rate = 16000;
inline constexpr size_t home_sound_frames = home_sound_sample_rate * 180 / 1000;

struct HomeSound {
    int16_t samples[home_sound_frames];
};

namespace home_sound_detail {
constexpr int32_t sine_q15(uint32_t phase) {
    const int32_t half = static_cast<int32_t>(phase & 0x7fffu);
    // Smooth parabolic approximation of one sine half-wave, in Q15.
    const int32_t magnitude = (4 * half * (32768 - half)) / 32768;
    const int32_t correction = ((magnitude * magnitude / 32768) - magnitude) * 9 / 40;
    const int32_t shaped = magnitude + correction;
    return (phase & 0x8000u) ? -shaped : shaped;
}

constexpr HomeSound compose() {
    HomeSound sound{};
    uint32_t phase = 0;
    uint32_t fifth = 0;
    constexpr int32_t frames = static_cast<int32_t>(home_sound_frames);
    constexpr int32_t attack = home_sound_sample_rate * 12 / 1000;
    for (int32_t i = 0; i < frames; ++i) {
        // Ease the pitch glide as the application folds out of view.
        const int32_t remaining = 1024 * (frames - 1 - i) / (frames - 1);
        const int32_t pitch = 480 + 360 * remaining * remaining / (1024 * 1024);
        const int32_t rise = i < attack ? 1024 * i / attack : 1024;
        const int32_t tail = i < attack ? 1024 : 1024 * (frames - 1 - i) / (frames - 1 - attack);
        const int32_t envelope = rise * tail * tail / (1024 * 1024);
        const int32_t voices = (sine_q15(phase) * 8200 + sine_q15(fifth) * 3200) / 32768;
        sound.samples[i] = static_cast<int16_t>(voices * envelope / 1024);
        phase += static_cast<uint32_t>(pitch) * 65536u / home_sound_sample_rate;
        fifth += static_cast<uint32_t>(pitch) * 98304u / home_sound_sample_rate;
    }
    return sound;
}
} // namespace home_sound_detail

inline constexpr HomeSound home_sound = home_sound_detail::compose();
static_assert(home_sound.samples[0] == 0 && home_sound.samples[home_sound_frames - 1] == 0,
              "HOME chime must begin and end at silence");

} // namespace pocketos
