#include "infrastructure/pns_resolution_unifications.hpp"

pns_resolution_unifications::pns_resolution_unifications()
    : unifications_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_resolution_unifications::record_unification(const pns_path* node,
                                                     pns_resolution_unification unification) {
    const bool inserted = unifications_.insert({node, unification}).second;
    DEBUG_ASSERT(inserted);
    frame_stack_.top().recorded_nodes_.push_back(node);
}

const pns_resolution_unification& pns_resolution_unifications::find_unification(const pns_path* node) const {
    return unifications_.at(node);
}

void pns_resolution_unifications::push_frame() {
    frame_stack_.push(frame{});
}

void pns_resolution_unifications::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    for (const pns_path* node : frame_stack_.top().recorded_nodes_)
        unifications_.erase(node);
    frame_stack_.pop();
}
