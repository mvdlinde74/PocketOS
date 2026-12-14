#pragma once
#include "sequencer.h"
#include <stddef.h>
#include <stdint.h>

namespace riddim {
// Loaded values need not be multiples of 25; always stay in range.
constexpr uint8_t cycle_percent(uint8_t value,uint8_t minimum){
    if(value<minimum || value>=200)return minimum;
    return uint8_t(value>175?200:value+25);
}
struct Pattern {
    uint16_t pads[8] = {0x1111,0x1010,0x4444,0x8080,0xEEEE,0x1041,0x0000,0x8000};
    uint8_t level[8] = {85,65,48,42,60,45,35,35};
    uint8_t muted = 0;
    uint8_t solo = 0;
    unsigned bpm = 150;
    uint8_t pitch[8] = {100,100,100,100,100,100,100,100};
    uint8_t decay[8] = {100,100,100,100,100,100,100,100};
    // 0=original voice, 1=triangle, 2=square, 3=saw, 4=noise.
    uint8_t wave[8] = {};
};
class Synth {
public:
    static constexpr uint32_t rate = 16000;
    static constexpr size_t max_frames = rate * 4;
    static size_t frames_for(unsigned bpm) {
        return bpm>=60 && bpm<=200 ? (size_t(rate)*240+bpm-1)/bpm : 0;
    }
    // Render one bar into caller-owned mono S16. No heap, platform or GUI clock.
    bool render(const Pattern& p, int16_t* out, size_t capacity) {
        const size_t n=frames_for(p.bpm);
        if (!out || !n || capacity<n || !seq_.configure(rate,p.bpm)) return false;
        for(unsigned t=0;t<8;++t) {
            voice_[t]=Voice{};
            for(unsigned s=0;s<16;++s) seq_.set(t,s,(p.pads[t]&(1u<<s))!=0);
        }
        noise_=0x12345678u;
        for(size_t i=0;i<n;++i) {
            const uint8_t mask=seq_.tick();
            int32_t mix=0;
            for(unsigned t=0;t<8;++t) {
                if(mask&(1u<<t)) voice_[t]=Voice{0,0,true};
                const int32_t sample=next(t,p);
                if(!(p.muted&(1u<<t)) && (!p.solo || (p.solo&(1u<<t)))) {
                    const unsigned gain=p.level[t]>100?100:p.level[t];
                    mix+=sample*int32_t(gain)/100;
                }
            }
            // Short fade at the end of the preview avoids abrupt truncation.
            if(n-i<64) mix=mix*int32_t(n-i)/64;
            if(mix>32767) mix=32767;
            if(mix<-32768) mix=-32768;
            out[i]=static_cast<int16_t>(mix);
        }
        return true;
    }
private:
    struct Voice { uint32_t phase=0, age=0; bool active=false; };
    Voice voice_[8]={};
    Sequencer seq_;
    uint32_t noise_=1;
    int32_t noise() {
        noise_^=noise_<<13; noise_^=noise_>>17; noise_^=noise_<<5;
        return int32_t(noise_&65535u)-32768;
    }
    int32_t next(unsigned t,const Pattern& p) {
        auto& v=voice_[t];
        constexpr unsigned lengths[8]={2400,1600,480,2000,1700,2200,1400,3000};
        constexpr unsigned pitches[8]={55,180,800,400,110,440,660,220};
        const unsigned decay=p.decay[t]<25?25:p.decay[t]>200?200:p.decay[t];
        const unsigned length=lengths[t]*decay/100;
        if(!v.active || v.age>=length) { v.active=false; return 0; }
        const unsigned pitch=p.pitch[t]<50?50:p.pitch[t]>200?200:p.pitch[t];
        unsigned hz=pitches[t]*pitch/100;
        if(t==0) hz+=90*(length-v.age)/length;
        if(t==7) hz+=300*v.age/length;
        v.phase+=uint32_t((uint64_t(hz)<<32)/rate);
        const int32_t ramp=int32_t(v.phase>>16)-32768;
        const int32_t triangle=(ramp<0?-ramp:ramp)*2-32768;
        const int32_t square=ramp<0?-32768:32767;
        int32_t wave=triangle;
        if(t==1) wave=(noise()*3+triangle)/4;
        if(t==2 || t==3) wave=noise();
        if(t==4) wave=(square+triangle)/2;
        if(t==5 || t==7) wave=ramp;
        if(t==6) wave=square;
        switch(p.wave[t]){
        case 1:wave=triangle;break;
        case 2:wave=square;break;
        case 3:wave=ramp;break;
        case 4:wave=noise();break;
        default:break;
        }
        const int32_t envelope=int32_t(length-v.age);
        ++v.age;
        return (wave/8)*envelope/int32_t(length);
    }
};
}
