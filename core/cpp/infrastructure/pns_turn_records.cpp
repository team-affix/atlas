#include "infrastructure/pns_turn_records.hpp"

pns_turn_records::pns_turn_records()
    : records_()
    , recorded_nodes_()
    , frame_starts_() {}

void pns_turn_records::record_turn(const pns_path* node, pns_turn_record record) {
    const bool inserted = records_.insert({node, std::move(record)}).second;
    DEBUG_ASSERT(inserted);
    recorded_nodes_.push_back(node);
}

const pns_turn_record* pns_turn_records::find_turn(const pns_path* node) const {
    const auto it = records_.find(node);
    if (it == records_.end())
        return nullptr;
    return &it->second;
}

void pns_turn_records::push_frame() {
    frame_starts_.push_back(recorded_nodes_.size());
}

void pns_turn_records::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (recorded_nodes_.size() > frame_start) {
        records_.erase(recorded_nodes_.back());
        recorded_nodes_.pop_back();
    }
    frame_starts_.pop_back();
}
