#include "infrastructure/pns_resolution_nodes.hpp"

pns_resolution_nodes::pns_resolution_nodes()
    : nodes_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_resolution_nodes::record_node(const resolution_lineage* rl, const pns_path* node) {
    const bool inserted = nodes_.insert({rl, node}).second;
    DEBUG_ASSERT(inserted);
    frame_stack_.top().recorded_resolutions_.push_back(rl);
}

const pns_path* pns_resolution_nodes::find_node(const resolution_lineage* rl) const {
    return nodes_.at(rl);
}

size_t pns_resolution_nodes::resolution_count() const {
    return nodes_.size();
}

void pns_resolution_nodes::push_frame() {
    frame_stack_.push(frame{});
}

void pns_resolution_nodes::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    for (const resolution_lineage* rl : frame_stack_.top().recorded_resolutions_)
        nodes_.erase(rl);
    frame_stack_.pop();
}
