#include "infrastructure/pns_resolution_unifications.hpp"

pns_resolution_unifications::pns_resolution_unifications()
    : unifications_()
    , recorded_nodes_()
    , frame_starts_() {}

void pns_resolution_unifications::record_unification(const pns_path* node,
                                                     pns_resolution_unification unification) {
    const bool inserted = unifications_.insert({node, unification}).second;
    DEBUG_ASSERT(inserted);
    recorded_nodes_.push_back(node);
}

const pns_resolution_unification& pns_resolution_unifications::find_unification(const pns_path* node) const {
    return unifications_.at(node);
}

void pns_resolution_unifications::push_frame() {
    frame_starts_.push_back(recorded_nodes_.size());
}

void pns_resolution_unifications::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (recorded_nodes_.size() > frame_start) {
        unifications_.erase(recorded_nodes_.back());
        recorded_nodes_.pop_back();
    }
    frame_starts_.pop_back();
}
