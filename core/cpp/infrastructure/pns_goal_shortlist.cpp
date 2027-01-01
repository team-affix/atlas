#include "infrastructure/pns_goal_shortlist.hpp"

pns_goal_shortlist::pns_goal_shortlist()
    : goals_() {}

void pns_goal_shortlist::assign_goals(const std::set<const goal_lineage*>& goals) {
    goals_ = goals;
}

const std::set<const goal_lineage*>& pns_goal_shortlist::list_active_goals() const {
    return goals_;
}
