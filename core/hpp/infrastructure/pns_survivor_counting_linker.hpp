#ifndef PNS_SURVIVOR_COUNTING_LINKER_HPP
#define PNS_SURVIVOR_COUNTING_LINKER_HPP

#include "value_objects/lineage.hpp"

// Fills the candidate activator's link slot: links a candidate whose head unified, then counts it as a survivor.
template<typename ILinkGoalCandidate, typename ICountSurvivor>
struct pns_survivor_counting_linker {
    pns_survivor_counting_linker(ILinkGoalCandidate& link_goal_candidate, ICountSurvivor& count_survivor);
    void link_goal_candidate(const goal_lineage* gl, rule_id r);

private:
    ILinkGoalCandidate& link_goal_candidate_;
    ICountSurvivor& count_survivor_;
};

#define PNS_SURVIVOR_COUNTING_LINKER_TEMPLATE template<typename ILinkGoalCandidate, typename ICountSurvivor>
#define PNS_SURVIVOR_COUNTING_LINKER          pns_survivor_counting_linker<ILinkGoalCandidate, ICountSurvivor>

PNS_SURVIVOR_COUNTING_LINKER_TEMPLATE
PNS_SURVIVOR_COUNTING_LINKER::pns_survivor_counting_linker(ILinkGoalCandidate& link_goal_candidate,
                                                           ICountSurvivor& count_survivor)
    : link_goal_candidate_(link_goal_candidate)
    , count_survivor_(count_survivor) {}

PNS_SURVIVOR_COUNTING_LINKER_TEMPLATE
void PNS_SURVIVOR_COUNTING_LINKER::link_goal_candidate(const goal_lineage* gl, rule_id r) {
    link_goal_candidate_.link_goal_candidate(gl, r);
    count_survivor_.count_survivor(gl);
}

#undef PNS_SURVIVOR_COUNTING_LINKER
#undef PNS_SURVIVOR_COUNTING_LINKER_TEMPLATE

#endif
