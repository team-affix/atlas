#include "infrastructure/pns_turn_records.hpp"

pns_turn_records::pns_turn_records()
    : records_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_turn_records::record_turn(const pns_path* node, pns_turn_record record) {
    const bool inserted = records_.insert({node, std::move(record)}).second;
    DEBUG_ASSERT(inserted);
    frame_stack_.top().recorded_nodes_.push_back(node);
}

const pns_turn_record* pns_turn_records::find_turn(const pns_path* node) const {
    const auto it = records_.find(node);
    if (it == records_.end())
        return nullptr;
    return &it->second;
}

void pns_turn_records::push_frame() {
    frame_stack_.push(frame{});
}

void pns_turn_records::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    for (const pns_path* node : frame_stack_.top().recorded_nodes_)
        records_.erase(node);
    frame_stack_.pop();
}
