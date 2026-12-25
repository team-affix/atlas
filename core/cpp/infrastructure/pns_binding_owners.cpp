#include "infrastructure/pns_binding_owners.hpp"

pns_binding_owners::pns_binding_owners()
    : owners_()
    , recorded_keys_()
    , frame_starts_() {}

void pns_binding_owners::record_owner(uint32_t global_key, const pns_path* owner) {
    const bool inserted = owners_.insert({global_key, owner}).second;
    DEBUG_ASSERT(inserted);
    recorded_keys_.push_back(global_key);
}

const pns_path* pns_binding_owners::find_owner(uint32_t global_key) const {
    return owners_.at(global_key);
}

void pns_binding_owners::push_frame() {
    frame_starts_.push_back(recorded_keys_.size());
}

void pns_binding_owners::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (recorded_keys_.size() > frame_start) {
        owners_.erase(recorded_keys_.back());
        recorded_keys_.pop_back();
    }
    frame_starts_.pop_back();
}
