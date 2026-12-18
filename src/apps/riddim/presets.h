#pragma once
#include "bank.h"
// Island presets (DUSHI-001): a small, read-only bank of original Aruba and
// Jamaica inspired patterns by Team Dushi (MIT, same as PocketOS). They are
// only ever copied into an EMPTY bank slot; a slot with any pad or melody
// note is never touched. Nothing here changes the saved bank format: a loaded
// preset is an ordinary editable Pattern and is persisted only by SAVE.
namespace riddim {
struct IslandPreset {
    const char* name;
    unsigned bpm;
    // KICK, CLAP, HAT, OPEN, BASS, LEAD, CHIP, FX; 'x' = hit, step 1 first.
    const char* pads[8];
    uint8_t melody[16];   // MIDI notes, 0 = rest
    uint8_t melody_wave;  // 1 triangle, 2 square, 3 saw
    uint8_t pitch[8];     // 0 keeps the Pattern default (100)
    uint8_t decay[8];     // 0 keeps the Pattern default (100)
    uint8_t wave[8];      // 0 keeps the track's own voice
};
constexpr uint16_t island_steps(const char* s){
    uint16_t mask=0;
    for(unsigned i=0;i<16&&s[i];++i)if(s[i]=='x')mask=uint16_t(mask|(1u<<i));
    return mask;
}
// LEAD is retuned and softened into a low hand drum (the Aruban tambú),
// HAT carries the wiri (scraper) or the shaker, CHIP plays the skank.
constexpr IslandPreset island_presets[]={
    {"TWO ISLANDS",96,
     {"x.......x.......","....x.......x...","x.x.x.x.x.x.x.x.","..............x.",
      "x..x..x.x..x..x.","x..x..x...x.x...","................","................"},
     {67,0,0,64,0,0,62,0,60,0,0,62,0,64,0,0},1,
     {0,0,0,0,0,50,0,0},{0,0,0,0,0,75,0,0},{0,0,0,0,0,1,0,0}},
    {"IRIE DROP",76,
     {"........x.......","........x.......","x.x.x.x.x.x.x.x.","................",
      "x.....x...x.....","................","....x.......x...","................"},
     {},1,
     {0,120,0,0,0,0,75,0},{0,60,0,0,125,0,50,0},{}},
    {"YARD SHAKE",100,
     {"x......xx.......","....x.......x...","..x...x...x...x.","...............x",
      "x..x..x...x.x...","................","................","...............x"},
     {},1,
     {},{0,0,0,0,150,0,0,50},{}},
    {"DEMBOW DUSHI",92,
     {"x...x...x...x...","...x..x....x..x.","x.x.x.x.x.x.x.x.","................",
      "x.......x.......","................","......x.......x.","................"},
     {57,0,0,0,0,0,60,0,57,0,0,0,0,0,64,0},2,
     {},{},{}},
    {"TAMBU NIGHT",88,
     {"x.......x.......","....x.......x...","x.xxx.xxx.xxx.xx","................",
      "x.........x.....","x..x..x...x.x...","................","................"},
     {},1,
     {0,0,125,0,0,50,0,0},{0,0,50,0,0,75,0,0},{0,0,0,0,0,1,0,0}},
    {"COMBINA 297",124,
     {"x...x...x...x...","..x...x...x...x.","x.xxx.xxx.xxx.xx","................",
      "x..x..x.x..x..x.","................","...x.......x....","................"},
     {64,0,67,0,69,0,67,0,64,0,62,0,60,0,62,0},3,
     {},{0,0,50,0,0,0,0,0},{}},
};
constexpr unsigned island_count=sizeof island_presets/sizeof island_presets[0];

// Empty means: no pad hit and no melody note anywhere in the slot.
inline bool island_slot_empty(const Pattern& p){
    for(auto v:p.pads)if(v)return false;
    for(auto v:p.melody)if(v)return false;
    return true;
}
inline Pattern island_pattern(const IslandPreset& preset){
    Pattern p;
    p.bpm=preset.bpm;
    for(unsigned t=0;t<8;++t){
        p.pads[t]=island_steps(preset.pads[t]);
        if(preset.pitch[t])p.pitch[t]=preset.pitch[t];
        if(preset.decay[t])p.decay[t]=preset.decay[t];
        p.wave[t]=preset.wave[t];
    }
    for(unsigned s=0;s<16;++s)p.melody[s]=preset.melody[s];
    p.melody_wave=preset.melody_wave;
    return p;
}
// Copy preset `index` into the first empty slot and select it. Returns the
// slot number, or -1 when the index is invalid or no slot is empty: the bank
// is then left exactly as it was.
inline int island_load(Bank& bank,unsigned index){
    if(index>=island_count)return -1;
    for(unsigned i=0;i<Bank::count;++i){
        if(!island_slot_empty(bank.patterns[i]))continue;
        bank.patterns[i]=island_pattern(island_presets[index]);
        bank.selected=i;
        return int(i);
    }
    return -1;
}
}
