#ifndef PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_HPP
#define PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_HPP

#include "value_objects/lineage.hpp"

// Fills the deactivation slot of the router that unification's eliminations go through: counts the head elimination
// against the candidate's goal, then deactivates the candidate.
template<typename ICountHeadElimination, typename IDeactivateCandidate>
struct pns_head_elimination_counting_deactivator {
    pns_head_elimination_counting_deactivator(ICountHeadElimination& count_head_elimination,
                                              IDeactivateCandidate& deactivate_candidate);
    void deactivate(const resolution_lineage* rl);

private:
    ICountHeadElimination& count_head_elimination_;
    IDeactivateCandidate& deactivate_candidate_;
};

#define PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_TEMPLATE \
    template<typename ICountHeadElimination, typename IDeactivateCandidate>
#define PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR \
    pns_head_elimination_counting_deactivator<ICountHeadElimination, IDeactivateCandidate>

PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_TEMPLATE
PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR::pns_head_elimination_counting_deactivator(
    ICountHeadElimination& count_head_elimination,
    IDeactivateCandidate& deactivate_candidate)
    : count_head_elimination_(count_head_elimination)
    , deactivate_candidate_(deactivate_candidate) {}

PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_TEMPLATE
void PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR::deactivate(const resolution_lineage* rl) {
    count_head_elimination_.count_head_elimination(rl->parent);
    deactivate_candidate_.deactivate(rl);
}

#undef PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR
#undef PNS_HEAD_ELIMINATION_COUNTING_DEACTIVATOR_TEMPLATE

#endif
