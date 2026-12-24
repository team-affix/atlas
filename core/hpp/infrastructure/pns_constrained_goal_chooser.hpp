#ifndef PNS_CONSTRAINED_GOAL_CHOOSER_HPP
#define PNS_CONSTRAINED_GOAL_CHOOSER_HPP

#include <cstddef>
#include "value_objects/lineage.hpp"
#include "debug_assert.hpp"

// Chooses the most constrained active goal: the lowest fraction of its candidates surviving head unification, divided
// by one plus its shared degree (how many other goals reach its representatives). Ties go to the goal listed first.
template<typename IListActiveGoals, typename IFindSurvivorFraction, typename IFindSharedDegree>
struct pns_constrained_goal_chooser {
    pns_constrained_goal_chooser(IListActiveGoals& list_active_goals,
                                 IFindSurvivorFraction& find_survivor_fraction,
                                 IFindSharedDegree& find_shared_degree);
    const goal_lineage* choose_goal() const;

private:
    IListActiveGoals& list_active_goals_;
    IFindSurvivorFraction& find_survivor_fraction_;
    IFindSharedDegree& find_shared_degree_;
};

#define PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE \
    template<typename IListActiveGoals, typename IFindSurvivorFraction, typename IFindSharedDegree>
#define PNS_CONSTRAINED_GOAL_CHOOSER \
    pns_constrained_goal_chooser<IListActiveGoals, IFindSurvivorFraction, IFindSharedDegree>

PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE
PNS_CONSTRAINED_GOAL_CHOOSER::pns_constrained_goal_chooser(IListActiveGoals& list_active_goals,
                                                           IFindSurvivorFraction& find_survivor_fraction,
                                                           IFindSharedDegree& find_shared_degree)
    : list_active_goals_(list_active_goals)
    , find_survivor_fraction_(find_survivor_fraction)
    , find_shared_degree_(find_shared_degree) {}

PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE
const goal_lineage* PNS_CONSTRAINED_GOAL_CHOOSER::choose_goal() const {
    const auto& goals = list_active_goals_.list_active_goals();
    DEBUG_ASSERT(!goals.empty());
    const goal_lineage* chosen = nullptr;
    double chosen_score = 0;
    for (const goal_lineage* gl : goals) {
        const double fraction = find_survivor_fraction_.find_survivor_fraction(gl);
        const size_t degree = find_shared_degree_.find_shared_degree(gl);
        const double score = fraction / static_cast<double>(1 + degree);
        const bool more_constrained = chosen == nullptr || score < chosen_score;
        if (!more_constrained)
            continue;
        chosen = gl;
        chosen_score = score;
    }
    return chosen;
}

#undef PNS_CONSTRAINED_GOAL_CHOOSER
#undef PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE

#endif
