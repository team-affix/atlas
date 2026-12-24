#ifndef PNS_CONSTRAINED_GOAL_CHOOSER_HPP
#define PNS_CONSTRAINED_GOAL_CHOOSER_HPP

#include <cstddef>
#include <vector>
#include "value_objects/lineage.hpp"
#include "debug_assert.hpp"

// Chooses the most constrained active goal: the lowest fraction of its candidates surviving head unification, divided
// by one plus its shared degree (how many other goals reach its representatives). Ties go to the goal activated first.
template<typename IListInActivationOrder, typename IFindSurvivorFraction, typename IFindSharedDegree>
struct pns_constrained_goal_chooser {
    pns_constrained_goal_chooser(IListInActivationOrder& list_in_activation_order,
                                 IFindSurvivorFraction& find_survivor_fraction,
                                 IFindSharedDegree& find_shared_degree);
    const goal_lineage* choose_goal() const;

private:
    IListInActivationOrder& list_in_activation_order_;
    IFindSurvivorFraction& find_survivor_fraction_;
    IFindSharedDegree& find_shared_degree_;
};

#define PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE \
    template<typename IListInActivationOrder, typename IFindSurvivorFraction, typename IFindSharedDegree>
#define PNS_CONSTRAINED_GOAL_CHOOSER \
    pns_constrained_goal_chooser<IListInActivationOrder, IFindSurvivorFraction, IFindSharedDegree>

PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE
PNS_CONSTRAINED_GOAL_CHOOSER::pns_constrained_goal_chooser(IListInActivationOrder& list_in_activation_order,
                                                           IFindSurvivorFraction& find_survivor_fraction,
                                                           IFindSharedDegree& find_shared_degree)
    : list_in_activation_order_(list_in_activation_order)
    , find_survivor_fraction_(find_survivor_fraction)
    , find_shared_degree_(find_shared_degree) {}

PNS_CONSTRAINED_GOAL_CHOOSER_TEMPLATE
const goal_lineage* PNS_CONSTRAINED_GOAL_CHOOSER::choose_goal() const {
    const std::vector<const goal_lineage*> goals = list_in_activation_order_.list_in_activation_order();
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
