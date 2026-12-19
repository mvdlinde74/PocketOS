#pragma once
#include "apps/app_support.h"

namespace pocketos_app {
// List GUI callbacks consume state synchronously, without retaining its address.
// Copy from the per-instance byte store into a real, aligned C++ object and
// write back at scope exit, including early-return paths. No cast to a typed
// object in the byte store, allocation, or cross-instance mutable global.
class ScopedListState {
public:
    explicit ScopedListState(PocketOSAppContext& c)
        : bytes_(static_cast<uint8_t*>(c.private_memory(1+sizeof(value)))) {
        static_assert(1+sizeof(value)<=POCKETOS_PRIVATE_MEMORY_BYTES,
                      "list state must fit private memory");
        if (bytes_ && bytes_[0]==1) memcpy(&value,bytes_+1,sizeof(value));
    }
    ~ScopedListState() {
        if (bytes_) { memcpy(bytes_+1,&value,sizeof(value)); bytes_[0]=1; }
    }
    ScopedListState(const ScopedListState&) = delete;
    ScopedListState& operator=(const ScopedListState&) = delete;
    PocketOSListViewState value{};
private:
    uint8_t* bytes_;
};
} // namespace pocketos_app
