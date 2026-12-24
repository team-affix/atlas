#ifndef PNS_CANDIDATE_COUNTING_ACTIVATOR_HPP
#define PNS_CANDIDATE_COUNTING_ACTIVATOR_HPP

#include "value_objects/lineage.hpp"

// Fills the candidate-activation slot: counts the candidate against its goal, then activates it.
template<typename ICountCandidate, typename IActivateCandidate>
struct pns_candidate_counting_activator {
    pns_candidate_counting_activator(ICountCandidate& count_candidate, IActivateCandidate& activate_candidate);
    void activate(const resolution_lineage* rl);

private:
    ICountCandidate& count_candidate_;
    IActivateCandidate& activate_candidate_;
};

#define PNS_CANDIDATE_COUNTING_ACTIVATOR_TEMPLATE template<typename ICountCandidate, typename IActivateCandidate>
#define PNS_CANDIDATE_COUNTING_ACTIVATOR          pns_candidate_counting_activator<ICountCandidate, IActivateCandidate>

PNS_CANDIDATE_COUNTING_ACTIVATOR_TEMPLATE
PNS_CANDIDATE_COUNTING_ACTIVATOR::pns_candidate_counting_activator(ICountCandidate& count_candidate,
                                                                   IActivateCandidate& activate_candidate)
    : count_candidate_(count_candidate)
    , activate_candidate_(activate_candidate) {}

PNS_CANDIDATE_COUNTING_ACTIVATOR_TEMPLATE
void PNS_CANDIDATE_COUNTING_ACTIVATOR::activate(const resolution_lineage* rl) {
    count_candidate_.count_candidate(rl->parent);
    activate_candidate_.activate(rl);
}

#undef PNS_CANDIDATE_COUNTING_ACTIVATOR
#undef PNS_CANDIDATE_COUNTING_ACTIVATOR_TEMPLATE

#endif
