#include "infrastructure/pns_binding_owners.hpp"

pns_binding_owners::pns_binding_owners()
    : owners_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_binding_owners::record_owner(uint32_t global_key, const pns_path* owner) {
    const bool inserted = owners_.insert({global_key, owner}).second;
    DEBUG_ASSERT(inserted);
    frame_stack_.top().recorded_keys_.push_back(global_key);
}

const pns_path* pns_binding_owners::find_owner(uint32_t global_key) const {
    return owners_.at(global_key);
}

void pns_binding_owners::push_frame() {
    frame_stack_.push(frame{});
}

void pns_binding_owners::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    for (const uint32_t global_key : frame_stack_.top().recorded_keys_)
        owners_.erase(global_key);
    frame_stack_.pop();
}
