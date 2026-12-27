#ifndef PNS_RESIDENCY_TRIMMER_HPP
#define PNS_RESIDENCY_TRIMMER_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Keeps the process's resident memory under a budget by paging out chunks of a region, least recently touched first.
// Once the resident memory is over the budget, chunks are paged out until it is at most 7/8 of the budget or no chunk
// touched since its last page-out is left. A chunk not touched since it was paged out is not paged out again.
template<typename IMeasureResidentBytes, typename IListChunkEpochs, typename IPageOutChunk>
struct pns_residency_trimmer {
    pns_residency_trimmer(const IMeasureResidentBytes& measure_resident_bytes,
                          const IListChunkEpochs& list_chunk_epochs,
                          IPageOutChunk& page_out_chunk,
                          size_t budget_bytes);
    void trim_residency();

private:
    const IMeasureResidentBytes& measure_resident_bytes_;
    const IListChunkEpochs& list_chunk_epochs_;
    IPageOutChunk& page_out_chunk_;
    size_t budget_bytes_;
    size_t target_bytes_;
    std::vector<uint64_t> paged_out_epochs_;
    std::vector<std::pair<uint64_t, size_t>> candidates_;
};

#define PNS_RESIDENCY_TRIMMER_TEMPLATE \
    template<typename IMeasureResidentBytes, typename IListChunkEpochs, typename IPageOutChunk>
#define PNS_RESIDENCY_TRIMMER pns_residency_trimmer<IMeasureResidentBytes, IListChunkEpochs, IPageOutChunk>

PNS_RESIDENCY_TRIMMER_TEMPLATE
PNS_RESIDENCY_TRIMMER::pns_residency_trimmer(const IMeasureResidentBytes& measure_resident_bytes,
                                             const IListChunkEpochs& list_chunk_epochs,
                                             IPageOutChunk& page_out_chunk,
                                             size_t budget_bytes)
    : measure_resident_bytes_(measure_resident_bytes)
    , list_chunk_epochs_(list_chunk_epochs)
    , page_out_chunk_(page_out_chunk)
    , budget_bytes_(budget_bytes)
    , target_bytes_(budget_bytes - budget_bytes / 8)
    , paged_out_epochs_()
    , candidates_() {}

PNS_RESIDENCY_TRIMMER_TEMPLATE
void PNS_RESIDENCY_TRIMMER::trim_residency() {
    if (measure_resident_bytes_.measure_resident_bytes() <= budget_bytes_)
        return;
    const std::vector<uint64_t>& chunk_epochs = list_chunk_epochs_.list_chunk_epochs();
    paged_out_epochs_.resize(chunk_epochs.size(), 0);
    candidates_.clear();
    for (size_t chunk = 0; chunk < chunk_epochs.size(); ++chunk) {
        const bool touched_since_paged_out = chunk_epochs[chunk] > paged_out_epochs_[chunk];
        if (!touched_since_paged_out)
            continue;
        candidates_.emplace_back(chunk_epochs[chunk], chunk);
    }
    std::sort(candidates_.begin(), candidates_.end());
    for (const auto& [epoch, chunk] : candidates_) {
        page_out_chunk_.page_out_chunk(chunk);
        paged_out_epochs_[chunk] = epoch;
        if (measure_resident_bytes_.measure_resident_bytes() <= target_bytes_)
            return;
    }
}

#undef PNS_RESIDENCY_TRIMMER
#undef PNS_RESIDENCY_TRIMMER_TEMPLATE

#endif
