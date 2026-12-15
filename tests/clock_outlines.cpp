#include "resources/fonts/clock_outlines.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
    using namespace pocketos_clock_font;
    static Cache cache;
    assert(!cache.get(-1,64)&&!cache.get(12,64)&&!cache.get(0,513)&&!cache.get(0,0));
    assert(supported("06:30")&&!supported("abc"));
    for(int h:{64,128,256,384,512}){
        for(int i=0;i<12;++i){
            const auto* p=cache.get(i,h);
            assert(p&&cache.valid[i]);
            const int n=advance(i,h)*h;
            unsigned opaque=0,clear=0,partial=0;
            for(int j=0;j<n;++j){opaque+=p[j]==255;clear+=p[j]==0;partial+=p[j]>0&&p[j]<255;}
            assert(opaque&&clear&&partial);
            assert(cache.get(i,h)==p);
        }
        assert(width("06:30",h)==4*advance(0,h)+advance(10,h));
    }
    std::puts("Clock outlines: coverage, bounds, metrics and cache PASS");
}
