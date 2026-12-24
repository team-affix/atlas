#include "infrastructure/pns_goal_clashes.hpp"

pns_goal_clashes::pns_goal_clashes()
    : clashes_()
    , none_()
    , added_to_()
    , frame_starts_() {}

void pns_goal_clashes::add_clash(const goal_lineage* gl, pns_clash clash) {
    clashes_[gl].push_back(clash);
    added_to_.push_back(gl);
}

const std::vector<pns_clash>& pns_goal_clashes::get_clashes(const goal_lineage* gl) const {
    const auto it = clashes_.find(gl);
    if (it == clashes_.end())
        return none_;
    return it->second;
}

void pns_goal_clashes::push_frame() {
    frame_starts_.push_back(added_to_.size());
}

void pns_goal_clashes::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (added_to_.size() > frame_start) {
        list_t& clashes = clashes_.at(added_to_.back());
        clashes.pop_back();
        if (clashes.empty())
            clashes_.erase(added_to_.back());
        added_to_.pop_back();
    }
    frame_starts_.pop_back();
}
