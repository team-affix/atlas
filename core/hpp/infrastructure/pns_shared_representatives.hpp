#ifndef PNS_SHARED_REPRESENTATIVES_HPP
#define PNS_SHARED_REPRESENTATIVES_HPP

#include <cstdint>
#include <deque>
#include <list>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_shared_representatives_action.hpp"
#include "debug_assert.hpp"

// Indexes which tracked goals hold which representatives (the unbound variables a goal reaches through the shared
// bindings), both ways, and keeps the index current as bindings are made. Popping a frame undoes the changes since it
// was pushed.
template<typename IGetGoalExpr, typename ICollectRepresentatives>
struct pns_shared_representatives {
    pns_shared_representatives(IGetGoalExpr& get_goal_expr, ICollectRepresentatives& collect_representatives);
    void track_goal(const goal_lineage* gl);
    void untrack_goal(const goal_lineage* gl);
    void track_binding(uint32_t global_key, framed_expr value);
    const std::unordered_set<uint32_t>* find_representatives(const goal_lineage* gl) const;
    size_t count_goals_holding(uint32_t representative) const;

    void push_frame();
    void pop_frame();

private:
    struct frame {
        std::list<pns_shared_representatives_action> actions_;
    };

    using representative_set_t = std::unordered_set<uint32_t>;
    using goal_set_t = std::unordered_set<const goal_lineage*>;

    void insert_pair(const goal_lineage* gl, uint32_t representative);
    void erase_pair(const goal_lineage* gl, uint32_t representative);
    void link(const goal_lineage* gl, uint32_t representative);
    void unlink(const goal_lineage* gl, uint32_t representative);
    void log(pns_shared_representatives_action action);
    void undo_action(const pns_shared_representatives_action& action);

    IGetGoalExpr& get_goal_expr_;
    ICollectRepresentatives& collect_representatives_;
    std::unordered_map<const goal_lineage*, representative_set_t> representatives_of_goal_;
    std::unordered_map<uint32_t, goal_set_t> goals_of_representative_;
    std::stack<frame> frame_stack_;
};

#define PNS_SHARED_REPRESENTATIVES_TEMPLATE template<typename IGetGoalExpr, typename ICollectRepresentatives>
#define PNS_SHARED_REPRESENTATIVES          pns_shared_representatives<IGetGoalExpr, ICollectRepresentatives>

PNS_SHARED_REPRESENTATIVES_TEMPLATE
PNS_SHARED_REPRESENTATIVES::pns_shared_representatives(IGetGoalExpr& get_goal_expr,
                                                       ICollectRepresentatives& collect_representatives)
    : get_goal_expr_(get_goal_expr)
    , collect_representatives_(collect_representatives)
    , representatives_of_goal_()
    , goals_of_representative_()
    , frame_stack_(std::deque<frame>{frame{}}) {}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::track_goal(const goal_lineage* gl) {
    const framed_expr goal = get_goal_expr_.get(gl);
    const representative_set_t representatives = collect_representatives_.collect_representatives(goal);
    for (const uint32_t representative : representatives)
        insert_pair(gl, representative);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::untrack_goal(const goal_lineage* gl) {
    const auto it = representatives_of_goal_.find(gl);
    if (it == representatives_of_goal_.end())
        return;
    const std::vector<uint32_t> representatives(it->second.begin(), it->second.end());
    for (const uint32_t representative : representatives)
        erase_pair(gl, representative);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::track_binding(uint32_t global_key, framed_expr value) {
    const auto it = goals_of_representative_.find(global_key);
    if (it == goals_of_representative_.end())
        return;
    const std::vector<const goal_lineage*> goals(it->second.begin(), it->second.end());
    const representative_set_t representatives = collect_representatives_.collect_representatives(value);
    DEBUG_ASSERT(!representatives.contains(global_key));
    for (const goal_lineage* gl : goals) {
        erase_pair(gl, global_key);
        for (const uint32_t representative : representatives)
            insert_pair(gl, representative);
    }
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
const std::unordered_set<uint32_t>* PNS_SHARED_REPRESENTATIVES::find_representatives(const goal_lineage* gl) const {
    const auto it = representatives_of_goal_.find(gl);
    if (it == representatives_of_goal_.end())
        return nullptr;
    return &it->second;
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
size_t PNS_SHARED_REPRESENTATIVES::count_goals_holding(uint32_t representative) const {
    const auto it = goals_of_representative_.find(representative);
    if (it == goals_of_representative_.end())
        return 0;
    return it->second.size();
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::push_frame() {
    frame_stack_.push(frame{});
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::pop_frame() {
    DEBUG_ASSERT(frame_stack_.size() > 1);
    frame current = std::move(frame_stack_.top());
    frame_stack_.pop();
    for (auto it = current.actions_.rbegin(); it != current.actions_.rend(); ++it)
        undo_action(*it);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::insert_pair(const goal_lineage* gl, uint32_t representative) {
    const auto it = representatives_of_goal_.find(gl);
    const bool held = it != representatives_of_goal_.end() && it->second.contains(representative);
    if (held)
        return;
    link(gl, representative);
    log(pns_goal_representative_insert{gl, representative});
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::erase_pair(const goal_lineage* gl, uint32_t representative) {
    unlink(gl, representative);
    log(pns_goal_representative_erase{gl, representative});
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::link(const goal_lineage* gl, uint32_t representative) {
    representatives_of_goal_[gl].insert(representative);
    goals_of_representative_[representative].insert(gl);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::unlink(const goal_lineage* gl, uint32_t representative) {
    representative_set_t& representatives = representatives_of_goal_.at(gl);
    representatives.erase(representative);
    if (representatives.empty())
        representatives_of_goal_.erase(gl);
    goal_set_t& goals = goals_of_representative_.at(representative);
    goals.erase(gl);
    if (goals.empty())
        goals_of_representative_.erase(representative);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::log(pns_shared_representatives_action action) {
    frame_stack_.top().actions_.push_back(action);
}

PNS_SHARED_REPRESENTATIVES_TEMPLATE
void PNS_SHARED_REPRESENTATIVES::undo_action(const pns_shared_representatives_action& action) {
    if (const auto* insert = std::get_if<pns_goal_representative_insert>(&action)) {
        unlink(insert->gl, insert->representative);
        return;
    }
    const auto& erase = std::get<pns_goal_representative_erase>(action);
    link(erase.gl, erase.representative);
}

#undef PNS_SHARED_REPRESENTATIVES
#undef PNS_SHARED_REPRESENTATIVES_TEMPLATE

#endif
