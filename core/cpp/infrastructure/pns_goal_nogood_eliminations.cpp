#include "infrastructure/pns_goal_nogood_eliminations.hpp"

pns_goal_nogood_eliminations::pns_goal_nogood_eliminations()
    : nogoods_()
    , none_()
    , added_to_()
    , frame_starts_() {}

void pns_goal_nogood_eliminations::add_nogood_elimination(const goal_lineage* gl, const pns_path* nogood) {
    nogoods_[gl].push_back(nogood);
    added_to_.push_back(gl);
}

const std::vector<const pns_path*>& pns_goal_nogood_eliminations::get_nogood_eliminations(
    const goal_lineage* gl) const {
    const auto it = nogoods_.find(gl);
    if (it == nogoods_.end())
        return none_;
    return it->second;
}

void pns_goal_nogood_eliminations::push_frame() {
    frame_starts_.push_back(added_to_.size());
}

void pns_goal_nogood_eliminations::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (added_to_.size() > frame_start) {
        list_t& nogoods = nogoods_.at(added_to_.back());
        nogoods.pop_back();
        if (nogoods.empty())
            nogoods_.erase(added_to_.back());
        added_to_.pop_back();
    }
    frame_starts_.pop_back();
}
