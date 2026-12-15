#pragma once

#include "pocketos/contracts/ResourceManager.h"
#include "Filesystem.h"
#include <memory>
#include <new>
#include <utility>

namespace pocketos {

// Kernel-owned allowlisted catalogue. Entries and embedded payloads must
// outlive the manager. File-backed entries expose opaque bytes only; asset
// decoders/validation belong above this layer. No eviction: the contract
// guarantees pointer stability until the manager is destroyed.
class ManagedResources final : public ResourceManager
{
public:
    struct Entry {
        uint32_t id;
        Resource::Type type;
        const Resource* embedded;
        const char* path;
    };

    ManagedResources(Filesystem& fs,const Entry* catalogue,uint32_t count,
                     uint32_t byte_budget)
        : fs_(fs), catalogue_(catalogue), count_(count), budget_(byte_budget) {}
    ManagedResources(const ManagedResources&)=delete;
    ManagedResources& operator=(const ManagedResources&)=delete;

    const Resource* retrieve(uint32_t id) override {
        for(uint32_t i=0;i<used_slots_;++i)
            if(slots_[i].resource.id==id)return &slots_[i].resource;
        const Entry* entry=nullptr;
        for(uint32_t i=0;i<count_;++i)
            if(catalogue_[i].id==id){entry=&catalogue_[i];break;}
        if(!entry)return nullptr;
        if(entry->embedded) {
            const auto* r=entry->embedded;
            return r->id==id && r->type==entry->type &&
                   (!r->size || r->data) ? r : nullptr;
        }
        // External typed assets need a defined format and validator first.
        if(!entry->path || entry->type!=Resource::Type::Binary ||
           used_slots_==MAX_SLOTS)return nullptr;
        File* raw=nullptr;
        if(fs_.open(entry->path,File::Mode::Read,raw)!=File::Result::Ok || !raw)
            return nullptr;
        std::unique_ptr<File> f(raw);
        uint32_t bytes=0;
        if(f->size(bytes)!=File::Result::Ok || bytes>budget_-used_bytes_) {
            f->close();return nullptr;
        }
        std::unique_ptr<uint8_t[]> data;
        if(bytes) {
            data.reset(new(std::nothrow) uint8_t[bytes]);
            if(!data){f->close();return nullptr;}
        }
        uint32_t offset=0;
        while(offset<bytes) {
            uint32_t got=0;
            const uint32_t remain=bytes-offset;
            const uint32_t request=remain>512 ? 512 : remain;
            if(f->read(data.get()+offset,request,got)!=File::Result::Ok ||
               !got || got>request){f->close();return nullptr;}
            offset+=got;
        }
        if(f->close()!=File::Result::Ok)return nullptr;
        auto& slot=slots_[used_slots_++];
        slot.payload=std::move(data);
        slot.resource={id,entry->type,bytes,slot.payload.get()};
        used_bytes_+=bytes;
        return &slot.resource;
    }
private:
    static constexpr uint32_t MAX_SLOTS=16;
    struct Slot {
        Resource resource{};
        std::unique_ptr<uint8_t[]> payload;
    };
    Filesystem& fs_;
    const Entry* catalogue_;
    uint32_t count_;
    uint32_t budget_;
    uint32_t used_bytes_=0;
    uint32_t used_slots_=0;
    Slot slots_[MAX_SLOTS];
};
}
