#include "infrastructure/pns_active_goals.hpp"
#include <deque>
#include "debug_assert.hpp"

pns_active_goals::pns_active_goals()
    : goals_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_active_goals::insert_active_goal(const goal_lineage* gl) {
    const bool inserted = goals_.insert(gl).second;
    DEBUG_ASSERT(inserted);
    log(pns_active_goal_insert{gl});
}

void pns_active_goals::erase_active_goal(const goal_lineage* gl) {
    const bool erased = goals_.erase(gl) == 1;
    DEBUG_ASSERT(erased);
    log(pns_active_goal_erase{gl});
}

bool pns_active_goals::is_active_goal(const goal_lineage* gl) const {
    return goals_.contains(gl);
}

bool pns_active_goals::empty() const {
    return goals_.empty();
}

const std::set<const goal_lineage*>& pns_active_goals::list_active_goals() const {
    return goals_;
}

void pns_active_goals::push_frame() {
    frame_stack_.push(frame{});
}

void pns_active_goals::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    frame current = std::move(frame_stack_.top());
    frame_stack_.pop();
    for (auto it = current.actions_.rbegin(); it != current.actions_.rend(); ++it)
        undo_action(*it);
}

void pns_active_goals::log(pns_active_goals_action action) {
    frame_stack_.top().actions_.push_back(std::move(action));
}

void pns_active_goals::undo_action(const pns_active_goals_action& action) {
    if (const auto* insert = std::get_if<pns_active_goal_insert>(&action)) {
        goals_.erase(insert->gl);
        return;
    }
    goals_.insert(std::get<pns_active_goal_erase>(action).gl);
}
