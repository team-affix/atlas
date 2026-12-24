#include "infrastructure/pns_head_elimination_counts.hpp"
#include <deque>
#include "debug_assert.hpp"

pns_head_elimination_counts::pns_head_elimination_counts()
    : counts_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_head_elimination_counts::count_candidate(const goal_lineage* gl) {
    const auto it = counts_.find(gl);
    const pns_candidate_counts previous = it == counts_.end() ? pns_candidate_counts{0, 0} : it->second;
    assign(gl, pns_candidate_counts{previous.candidates + 1, previous.survivors});
}

void pns_head_elimination_counts::count_survivor(const goal_lineage* gl) {
    const pns_candidate_counts previous = counts_.at(gl);
    DEBUG_ASSERT(previous.survivors < previous.candidates);
    assign(gl, pns_candidate_counts{previous.candidates, previous.survivors + 1});
}

void pns_head_elimination_counts::count_head_elimination(const goal_lineage* gl) {
    const pns_candidate_counts previous = counts_.at(gl);
    DEBUG_ASSERT(previous.survivors > 0);
    assign(gl, pns_candidate_counts{previous.candidates, previous.survivors - 1});
}

double pns_head_elimination_counts::find_survivor_fraction(const goal_lineage* gl) const {
    const pns_candidate_counts counts = counts_.at(gl);
    return static_cast<double>(counts.survivors) / static_cast<double>(counts.candidates);
}

void pns_head_elimination_counts::push_frame() {
    frame_stack_.push(frame{});
}

void pns_head_elimination_counts::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    const std::vector<pns_candidate_counts_assign>& assigns = frame_stack_.top().assigns_;
    for (auto it = assigns.rbegin(); it != assigns.rend(); ++it)
        undo_action(*it);
    frame_stack_.pop();
}

void pns_head_elimination_counts::assign(const goal_lineage* gl, pns_candidate_counts counts) {
    const auto it = counts_.find(gl);
    const pns_candidate_counts previous = it == counts_.end() ? pns_candidate_counts{0, 0} : it->second;
    frame_stack_.top().assigns_.push_back(pns_candidate_counts_assign{gl, previous});
    counts_[gl] = counts;
}

void pns_head_elimination_counts::undo_action(const pns_candidate_counts_assign& action) {
    const bool had_none = action.previous == pns_candidate_counts{0, 0};
    if (had_none) {
        counts_.erase(action.goal);
        return;
    }
    counts_[action.goal] = action.previous;
}
