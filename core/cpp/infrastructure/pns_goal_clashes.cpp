#include "infrastructure/pns_goal_clashes.hpp"

pns_goal_clashes::pns_goal_clashes()
    : clashes_()
    , none_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_goal_clashes::add_clash(const goal_lineage* gl, pns_clash clash) {
    clashes_[gl].push_back(clash);
    frame_stack_.top().added_to_.push_back(gl);
}

const std::vector<pns_clash>& pns_goal_clashes::get_clashes(const goal_lineage* gl) const {
    const auto it = clashes_.find(gl);
    if (it == clashes_.end())
        return none_;
    return it->second;
}

void pns_goal_clashes::push_frame() {
    frame_stack_.push(frame{});
}

void pns_goal_clashes::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    const std::vector<const goal_lineage*>& added_to = frame_stack_.top().added_to_;
    for (auto it = added_to.rbegin(); it != added_to.rend(); ++it) {
        list_t& clashes = clashes_.at(*it);
        clashes.pop_back();
        if (!clashes.empty())
            continue;
        clashes_.erase(*it);
    }
    frame_stack_.pop();
}
