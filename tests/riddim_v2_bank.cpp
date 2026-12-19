#include "../src/apps/riddim/v2/preview.h"
#include <cassert>
#include <cstdio>
using namespace riddim::v2;
int main(){
    BankPatch b{};b.bank.assign(mapped_bank_key);assert(bankCount(b)==128);
    for(unsigned i=0;i<128;++i){
        b.program=uint8_t(i);SynthPatch patch{};
        assert(bankPreset(b,patch)&&validSynth(patch));
        assert(bankName(b)[0]);
    }
    b.bank.assign(local_bank_key);assert(bankCount(b)==8);
    SynthPatch patch{};assert(!bankPreset(b,patch));b.program=0;assert(bankPreset(b,patch));
    b.percussion=true;assert(!bankPreset(b,patch));b.percussion=false;
    b.bank.assign("UNKNOWN");assert(!bankPreset(b,patch)&&bankCount(b)==0);
    puts("RIDDIM V2 BANK PASS");
}
