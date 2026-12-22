#pragma once
#include <stdint.h>

namespace pocketos {

// Shared fixed-point easing for Silk transitions. Time subtraction supports
// uint32_t clock wrap; endpoints are exact even after a missed frame.
constexpr uint32_t motion_one=1024u;
inline uint32_t smoothstep_q10(uint32_t elapsed,uint32_t duration){
    if(!duration||elapsed>=duration)return motion_one;
    const uint32_t t=elapsed*motion_one/duration;
    return (t*t*(3072u-2u*t)+524288u)/1048576u;
}
inline int motion_pixels(int extent,uint32_t progress){
    return int((uint32_t(extent)*progress+512u)/motion_one);
}

// Reversible overlay position, sampled before retargeting. The duration
// scales to the remaining distance so repeated toggles never queue motion.
class OverlaySlide {
public:
    static constexpr uint32_t duration_ms=240;
    uint32_t sample(uint32_t now,bool enabled){
        if(!enabled||now-started_>=duration_){
            position_=target_;duration_=0;return position_;
        }
        const int eased=int(smoothstep_q10(now-started_,duration_));
        position_=uint32_t(int(from_)+(int(target_)-int(from_))*eased/int(motion_one));
        return position_;
    }
    void set(uint32_t now,bool enabled,bool open){
        sample(now,enabled);
        const uint32_t target=open?motion_one:0;
        if(target==target_)return;
        from_=position_;target_=target;started_=now;
        const uint32_t distance=from_>target_?from_-target_:target_-from_;
        duration_=(duration_ms*distance+motion_one-1)/motion_one;
        if(!enabled||!duration_){position_=target_;duration_=0;}
    }
    void reset(){*this=OverlaySlide{};}
    bool moving()const{return duration_!=0;}
    uint32_t position()const{return position_;}
private:
    uint32_t started_=0,duration_=0,position_=0,from_=0,target_=0;
};

constexpr uint32_t app_reveal_ms=240;
constexpr uint32_t theme_reveal_ms=220;
constexpr uint32_t toast_enter_ms=180;
constexpr uint32_t home_reveal_ms=320;
constexpr uint32_t home_hold_ms=60;
inline int home_panel_height(int height,uint32_t elapsed){
    if(elapsed<=home_hold_ms)return height;
    return height-motion_pixels(height,smoothstep_q10(elapsed-home_hold_ms,home_reveal_ms-home_hold_ms));
}

} // namespace pocketos
