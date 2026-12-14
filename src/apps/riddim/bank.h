#pragma once
#include "synth.h"
namespace riddim {
struct Bank {
    static constexpr unsigned count=16;
    static constexpr size_t bytes=6+count*28+4;
    Pattern patterns[count]{};
    unsigned selected=0;
    Bank(){for(unsigned i=1;i<count;++i)for(auto& pad:patterns[i].pads)pad=0;}
    Pattern& active(){return patterns[selected];}
    static uint32_t hash(const uint8_t* in,size_t n){
        uint32_t h=2166136261u;
        for(size_t i=0;i<n;++i){h^=in[i];h*=16777619u;}
        return h;
    }
    bool encode(uint8_t* out,size_t n) const {
        if(!out||n!=bytes||selected>=count)return false;
        for(const auto& p:patterns){
            if(p.bpm<60||p.bpm>200)return false;
            for(auto v:p.level)if(v>100)return false;
        }
        out[0]='R';out[1]='D';out[2]='M';out[3]='B';out[4]=1;out[5]=uint8_t(selected);
        size_t k=6;
        for(const auto& p:patterns){
            for(auto v:p.pads){out[k++]=uint8_t(v);out[k++]=uint8_t(v>>8);}
            for(auto v:p.level)out[k++]=v;
            out[k++]=p.muted;out[k++]=p.solo;
            out[k++]=uint8_t(p.bpm);out[k++]=uint8_t(p.bpm>>8);
        }
        const uint32_t h=hash(out,k);
        for(unsigned i=0;i<4;++i)out[k++]=uint8_t(h>>(8*i));
        return true;
    }
    bool decode(const uint8_t* in,size_t n){
        if(!in||n!=bytes||in[0]!='R'||in[1]!='D'||in[2]!='M'||in[3]!='B'||in[4]!=1||in[5]>=count)return false;
        const uint32_t h=hash(in,n-4);
        for(unsigned i=0;i<4;++i)if(in[n-4+i]!=uint8_t(h>>(8*i)))return false;
        Bank candidate;
        candidate.selected=in[5];size_t k=6;
        for(auto& p:candidate.patterns){
            for(auto& v:p.pads){v=uint16_t(in[k]|(unsigned(in[k+1])<<8));k+=2;}
            for(auto& v:p.level){v=in[k++];if(v>100)return false;}
            p.muted=in[k++];p.solo=in[k++];
            p.bpm=unsigned(in[k])|(unsigned(in[k+1])<<8);k+=2;
            if(p.bpm<60||p.bpm>200)return false;
        }
        *this=candidate;return true;
    }
};
}
