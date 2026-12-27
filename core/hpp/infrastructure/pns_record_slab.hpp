#ifndef PNS_RECORD_SLAB_HPP
#define PNS_RECORD_SLAB_HPP

#include <cstddef>
#include <vector>
#include "debug_assert.hpp"

// Hands out fixed-size records from chunks carved on demand. A record never crosses a chunk's end. A released record
// is handed out again before a new one is cut, the most recently released first. Record addresses never change.
template<typename ICarveChunk>
struct pns_record_slab {
    pns_record_slab(ICarveChunk& carve_chunk, size_t chunk_bytes, size_t record_bytes);
    void* allocate_record();
    void release_record(void* record);

private:
    ICarveChunk& carve_chunk_;
    size_t chunk_record_bytes_;
    size_t record_bytes_;
    std::byte* cursor_;
    std::byte* chunk_end_;
    std::vector<void*> released_;
};

#define PNS_RECORD_SLAB_TEMPLATE template<typename ICarveChunk>
#define PNS_RECORD_SLAB          pns_record_slab<ICarveChunk>

PNS_RECORD_SLAB_TEMPLATE
PNS_RECORD_SLAB::pns_record_slab(ICarveChunk& carve_chunk, size_t chunk_bytes, size_t record_bytes)
    : carve_chunk_(carve_chunk)
    , chunk_record_bytes_(chunk_bytes - chunk_bytes % record_bytes)
    , record_bytes_(record_bytes)
    , cursor_(nullptr)
    , chunk_end_(nullptr)
    , released_() {
    DEBUG_ASSERT(record_bytes > 0 && record_bytes <= chunk_bytes);
}

PNS_RECORD_SLAB_TEMPLATE
void* PNS_RECORD_SLAB::allocate_record() {
    if (!released_.empty()) {
        void* record = released_.back();
        released_.pop_back();
        return record;
    }
    if (cursor_ == chunk_end_) {
        cursor_ = carve_chunk_.carve_chunk();
        chunk_end_ = cursor_ + chunk_record_bytes_;
    }
    void* record = cursor_;
    cursor_ += record_bytes_;
    return record;
}

PNS_RECORD_SLAB_TEMPLATE
void PNS_RECORD_SLAB::release_record(void* record) {
    DEBUG_ASSERT(record != nullptr);
    released_.push_back(record);
}

#undef PNS_RECORD_SLAB
#undef PNS_RECORD_SLAB_TEMPLATE

#endif
