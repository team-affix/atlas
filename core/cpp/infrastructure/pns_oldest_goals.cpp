#include "infrastructure/pns_oldest_goals.hpp"

pns_oldest_goals::pns_oldest_goals()
    : next_rank_(0)
    , order_()
    , ranks_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_oldest_goals::insert_active_goal(const goal_lineage* gl) {
    const size_t rank = next_rank_;
    ++next_rank_;
    const bool inserted = ranks_.insert({gl, rank}).second;
    DEBUG_ASSERT(inserted);
    order_.insert({rank, gl});
    log(pns_oldest_goal_insert{gl, rank});
}

void pns_oldest_goals::erase_active_goal(const goal_lineage* gl) {
    const size_t rank = ranks_.at(gl);
    ranks_.erase(gl);
    order_.erase(rank);
    log(pns_oldest_goal_erase{gl, rank});
}

bool pns_oldest_goals::is_active_goal(const goal_lineage* gl) const {
    return ranks_.contains(gl);
}

bool pns_oldest_goals::empty() const {
    return order_.empty();
}

std::vector<const goal_lineage*> pns_oldest_goals::list_oldest_first() const {
    std::vector<const goal_lineage*> goals;
    goals.reserve(order_.size());
    for (const auto& [rank, gl] : order_)
        goals.push_back(gl);
    return goals;
}

void pns_oldest_goals::push_frame() {
    frame_stack_.push(frame{});
}

void pns_oldest_goals::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    frame current = std::move(frame_stack_.top());
    frame_stack_.pop();
    for (auto it = current.actions_.rbegin(); it != current.actions_.rend(); ++it)
        undo_action(*it);
}

void pns_oldest_goals::log(pns_oldest_goals_action action) {
    frame_stack_.top().actions_.push_back(std::move(action));
}

void pns_oldest_goals::undo_action(const pns_oldest_goals_action& action) {
    if (const auto* insert = std::get_if<pns_oldest_goal_insert>(&action)) {
        ranks_.erase(insert->gl);
        order_.erase(insert->rank);
        return;
    }
    const auto& erase = std::get<pns_oldest_goal_erase>(action);
    ranks_.insert({erase.gl, erase.rank});
    order_.insert({erase.rank, erase.gl});
}
