#include "infrastructure/pns_unit_goal_age_index.hpp"

pns_unit_goal_age_index::pns_unit_goal_age_index()
    : goal_by_age_()
    , age_by_goal_()
    , next_age_(0)
    , frame_stack_(std::deque<frame>{frame{}}) {}

void pns_unit_goal_age_index::push(const goal_lineage* gl) {
    if (age_by_goal_.contains(gl))
        return;
    const uint64_t age = next_age_;
    ++next_age_;
    goal_by_age_.emplace(age, gl);
    age_by_goal_.emplace(gl, age);
    log(unit_goal_age_insert{gl, age});
}

void pns_unit_goal_age_index::try_erase(const goal_lineage* gl) {
    const auto held = age_by_goal_.find(gl);
    if (held == age_by_goal_.end())
        return;
    const uint64_t age = held->second;
    goal_by_age_.erase(age);
    age_by_goal_.erase(held);
    log(unit_goal_age_erase{gl, age});
}

std::optional<const goal_lineage*> pns_unit_goal_age_index::oldest() const {
    if (goal_by_age_.empty())
        return std::nullopt;
    return goal_by_age_.begin()->second;
}

void pns_unit_goal_age_index::push_frame() { frame_stack_.push(frame{}); }

void pns_unit_goal_age_index::pop_frame() {
    auto current = std::move(frame_stack_.top());
    frame_stack_.pop();
    for (auto it = current.actions_.rbegin(); it != current.actions_.rend(); ++it)
        undo_action(*it);
}

void pns_unit_goal_age_index::log(unit_goal_age_index_action action) {
    DEBUG_ASSERT(!frame_stack_.empty());
    frame_stack_.top().actions_.push_back(std::move(action));
}

void pns_unit_goal_age_index::undo_action(const unit_goal_age_index_action& action) {
    if (std::holds_alternative<unit_goal_age_insert>(action)) {
        const unit_goal_age_insert& inserted = std::get<unit_goal_age_insert>(action);
        goal_by_age_.erase(inserted.age);
        age_by_goal_.erase(inserted.gl);
        return;
    }
    const unit_goal_age_erase& erased = std::get<unit_goal_age_erase>(action);
    goal_by_age_.emplace(erased.age, erased.gl);
    age_by_goal_.emplace(erased.gl, erased.age);
}
