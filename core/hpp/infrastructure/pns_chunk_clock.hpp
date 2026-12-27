#ifndef PNS_CHUNK_CLOCK_HPP
#define PNS_CHUNK_CLOCK_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

// Remembers, for each chunk of a region, the epoch in which an address inside it was last touched. Epochs start at 1
// and are advanced by the caller; a chunk never touched holds epoch 0.
template<typename IFindChunk>
struct pns_chunk_clock {
    pns_chunk_clock(const IFindChunk& find_chunk);
    void touch(const void* address);
    void advance_epoch();
    const std::vector<uint64_t>& list_chunk_epochs() const;

private:
    const IFindChunk& find_chunk_;
    uint64_t epoch_;
    std::vector<uint64_t> chunk_epochs_;
};

#define PNS_CHUNK_CLOCK_TEMPLATE template<typename IFindChunk>
#define PNS_CHUNK_CLOCK          pns_chunk_clock<IFindChunk>

PNS_CHUNK_CLOCK_TEMPLATE
PNS_CHUNK_CLOCK::pns_chunk_clock(const IFindChunk& find_chunk)
    : find_chunk_(find_chunk)
    , epoch_(1)
    , chunk_epochs_() {}

PNS_CHUNK_CLOCK_TEMPLATE
void PNS_CHUNK_CLOCK::touch(const void* address) {
    const size_t chunk = find_chunk_.find_chunk(address);
    if (chunk >= chunk_epochs_.size())
        chunk_epochs_.resize(chunk + 1, 0);
    chunk_epochs_[chunk] = epoch_;
}

PNS_CHUNK_CLOCK_TEMPLATE
void PNS_CHUNK_CLOCK::advance_epoch() {
    ++epoch_;
}

PNS_CHUNK_CLOCK_TEMPLATE
const std::vector<uint64_t>& PNS_CHUNK_CLOCK::list_chunk_epochs() const {
    return chunk_epochs_;
}

#undef PNS_CHUNK_CLOCK
#undef PNS_CHUNK_CLOCK_TEMPLATE

#endif
