#include "../src/apps/riddim/bank.h"
#include <array>
#include <cassert>
#include <cstdio>
int main(){
    riddim::Bank a,b;
    assert(a.patterns[0].pads[0]!=0 && a.patterns[1].pads[0]==0);
    a.selected=15;a.active().pads[7]=0x8001;a.active().bpm=137;
    a.active().level[3]=72;a.active().muted=2;a.active().solo=8;
    std::array<uint8_t,riddim::Bank::bytes> data{},copy{};
    assert(a.encode(data.data(),data.size()));
    assert(b.decode(data.data(),data.size()));
    assert(b.encode(copy.data(),copy.size()) && data==copy);
    assert(b.selected==15 && b.active().pads[7]==0x8001 && b.active().bpm==137);
    data[8]^=1;
    assert(!b.decode(data.data(),data.size()));
    assert(b.encode(data.data(),data.size()) && data==copy);
    assert(!b.decode(data.data(),data.size()-1));
    data[5]=16;
    const auto h=riddim::Bank::hash(data.data(),data.size()-4);
    for(unsigned i=0;i<4;++i)data[data.size()-4+i]=uint8_t(h>>(8*i));
    assert(!b.decode(data.data(),data.size()));
    b.active().level[0]=101;
    assert(!b.encode(data.data(),data.size()));
    std::puts("RIDDIM bank PASS");
}
