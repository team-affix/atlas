#include "infrastructure/pns_resolution_nodes.hpp"

pns_resolution_nodes::pns_resolution_nodes()
    : nodes_()
    , recorded_resolutions_()
    , frame_starts_() {}

void pns_resolution_nodes::record_node(const resolution_lineage* rl, const pns_path* node) {
    const bool inserted = nodes_.insert({rl, node}).second;
    DEBUG_ASSERT(inserted);
    recorded_resolutions_.push_back(rl);
}

const pns_path* pns_resolution_nodes::find_node(const resolution_lineage* rl) const {
    return nodes_.at(rl);
}

size_t pns_resolution_nodes::resolution_count() const {
    return nodes_.size();
}

void pns_resolution_nodes::push_frame() {
    frame_starts_.push_back(recorded_resolutions_.size());
}

void pns_resolution_nodes::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (recorded_resolutions_.size() > frame_start) {
        nodes_.erase(recorded_resolutions_.back());
        recorded_resolutions_.pop_back();
    }
    frame_starts_.pop_back();
}
