#include "infrastructure/pns_goal_nogood_eliminations.hpp"

pns_goal_nogood_eliminations::pns_goal_nogood_eliminations()
    : nogoods_()
    , none_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_goal_nogood_eliminations::add_nogood_elimination(const goal_lineage* gl, const pns_path* nogood) {
    nogoods_[gl].push_back(nogood);
    frame_stack_.top().added_to_.push_back(gl);
}

const std::vector<const pns_path*>& pns_goal_nogood_eliminations::get_nogood_eliminations(
    const goal_lineage* gl) const {
    const auto it = nogoods_.find(gl);
    if (it == nogoods_.end())
        return none_;
    return it->second;
}

void pns_goal_nogood_eliminations::push_frame() {
    frame_stack_.push(frame{});
}

void pns_goal_nogood_eliminations::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    const std::vector<const goal_lineage*>& added_to = frame_stack_.top().added_to_;
    for (auto it = added_to.rbegin(); it != added_to.rend(); ++it) {
        list_t& nogoods = nogoods_.at(*it);
        nogoods.pop_back();
        if (!nogoods.empty())
            continue;
        nogoods_.erase(*it);
    }
    frame_stack_.pop();
}
