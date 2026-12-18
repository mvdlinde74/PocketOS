// DUSHI-001: island presets load only into empty slots, render deterministically.
#include "../src/apps/riddim/presets.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace riddim;
static std::array<uint8_t,Bank::bytes> bytes_of(const Bank& b){
    std::array<uint8_t,Bank::bytes> out{};
    assert(b.encode(out.data(),out.size()));
    return out;
}
static std::vector<int16_t> render(const Pattern& p){
    Synth synth;std::vector<int16_t> pcm(Synth::max_frames);
    assert(synth.render(p,pcm.data(),pcm.size()));
    pcm.resize(Synth::frames_for(p.bpm));
    return pcm;
}
static bool same(const Pattern& a,const Pattern& b){
    return !std::memcmp(a.pads,b.pads,sizeof a.pads)&&!std::memcmp(a.level,b.level,sizeof a.level)
        &&a.muted==b.muted&&a.solo==b.solo&&a.bpm==b.bpm&&!std::memcmp(a.pitch,b.pitch,sizeof a.pitch)
        &&!std::memcmp(a.decay,b.decay,sizeof a.decay)&&!std::memcmp(a.wave,b.wave,sizeof a.wave)
        &&!std::memcmp(a.melody,b.melody,sizeof a.melody)&&a.melody_wave==b.melody_wave;
}
int main(){
    static_assert(island_count==6,"six island presets");
    static_assert(island_steps("x...............")==1&&island_steps("...............x")==0x8000);
    std::vector<std::vector<int16_t>> clips;
    for(unsigned i=0;i<island_count;++i){
        const auto& preset=island_presets[i];
        for(unsigned j=0;j<i;++j)assert(std::strcmp(preset.name,island_presets[j].name)!=0);
        for(auto pads:preset.pads)assert(std::strlen(pads)==16);
        const Pattern p=island_pattern(preset);
        assert(!island_slot_empty(p) && p.bpm==preset.bpm);
        // Every preset fits the existing saved format and its bounds.
        Bank bank;bank.patterns[1]=p;bytes_of(bank);
        const auto a=render(p),b=render(p);
        assert(a==b);
        bool sound=false;for(auto v:a)sound|=v!=0;
        assert(sound);
        for(const auto& other:clips)assert(other!=a);
        clips.push_back(a);
    }
    // P01 holds the factory pattern, so the first load lands in P02.
    Bank bank;
    const auto p01=bank.patterns[0];
    assert(island_load(bank,0)==1 && bank.selected==1);
    assert(same(bank.patterns[0],p01));
    assert(bank.patterns[1].pads[0]==island_steps(island_presets[0].pads[0]));
    // A slot with only a melody note or only one pad counts as used.
    bank.patterns[2].melody[5]=60;
    bank.patterns[3].pads[7]=0x0100;
    assert(island_load(bank,1)==4 && bank.selected==4);
    assert(bank.patterns[2].melody[5]==60 && bank.patterns[3].pads[7]==0x0100);
    // Fill the rest; when full nothing changes, not even the selection.
    for(unsigned slot=5;slot<Bank::count;++slot)assert(island_load(bank,slot%island_count)==int(slot));
    bank.selected=7;
    const auto full=bytes_of(bank);
    for(unsigned i=0;i<island_count;++i)assert(island_load(bank,i)==-1);
    assert(island_load(bank,island_count)==-1);
    assert(bytes_of(bank)==full && bank.selected==7);
    // Loaded presets survive the ordinary SAVE/LOAD codec unchanged.
    Bank copy;
    assert(copy.decode(full.data(),full.size()) && bytes_of(copy)==full);
    // Invalid index on a bank with room also changes nothing.
    Bank fresh;const auto before=bytes_of(fresh);
    assert(island_load(fresh,99)==-1 && bytes_of(fresh)==before);
    std::puts("RIDDIM island presets PASS");
}
