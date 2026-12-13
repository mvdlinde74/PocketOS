#include <stddef.h>
#include <stdint.h>

// Single-threaded bounded guest heap. 16-byte alignment, first-fit contiguous
// spans; metadata is separate from application bytes. No host allocation.
namespace {
constexpr size_t Block=16, Count=4096;
alignas(16) unsigned char heap[Block*Count];
uint16_t spans[Count];
constexpr uint16_t Tail=0xffff;
}
extern "C" void* malloc(size_t n) {
    if(!n) n=1;
    if(n>sizeof(heap)) return nullptr;
    const size_t need=(n+Block-1)/Block;
    size_t run=0;
    for(size_t i=0;i<Count;++i) {
        run=spans[i]?0:run+1;
        if(run==need) {
            const size_t first=i+1-need;
            spans[first]=static_cast<uint16_t>(need);
            for(size_t j=first+1;j<=i;++j) spans[j]=Tail;
            return heap+first*Block;
        }
    }
    return nullptr;
}
extern "C" void free(void* ptr) {
    if(!ptr) return;
    const uintptr_t p=reinterpret_cast<uintptr_t>(ptr);
    const uintptr_t start=reinterpret_cast<uintptr_t>(heap);
    if(p<start||p-start>=sizeof(heap)||(p-start)%Block) return;
    const size_t first=(p-start)/Block, n=spans[first];
    if(!n||n==Tail||n>Count-first) return;
    for(size_t j=0;j<n;++j) spans[first+j]=0;
}
extern "C" int pocket_heap_test() {
    void* a=malloc(32); void* b=malloc(33);
    if(!a||!b||a==b||reinterpret_cast<uintptr_t>(a)%Block||
       reinterpret_cast<uintptr_t>(b)%Block) return 0;
    free(a); void* c=malloc(32);
    if(c!=a) return 0;
    free(b);free(c);
    void* all=malloc(sizeof(heap));
    if(!all||malloc(1)) return 0;
    free(all);
    void* again=malloc(sizeof(heap));
    if(again!=all) return 0;
    free(again); return 1;
}
