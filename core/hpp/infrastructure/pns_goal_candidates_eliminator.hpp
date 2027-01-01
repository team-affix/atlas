#ifndef PNS_GOAL_CANDIDATES_ELIMINATOR_HPP
#define PNS_GOAL_CANDIDATES_ELIMINATOR_HPP

#include "value_objects/lineage.hpp"

// Eliminates every candidate a goal has left: drops each one's unification head and deactivates it.
template<typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IRemoveHead,
         typename IDeactivateCandidate>
struct pns_goal_candidates_eliminator {
    pns_goal_candidates_eliminator(const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                                   IMakeResolutionLineage& make_resolution_lineage,
                                   IRemoveHead& remove_head,
                                   IDeactivateCandidate& deactivate_candidate);
    void eliminate_candidates(const goal_lineage* gl);

private:
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IRemoveHead& remove_head_;
    IDeactivateCandidate& deactivate_candidate_;
};

#define PNS_GOAL_CANDIDATES_ELIMINATOR_TEMPLATE \
    template<typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IRemoveHead, \
             typename IDeactivateCandidate>
#define PNS_GOAL_CANDIDATES_ELIMINATOR \
    pns_goal_candidates_eliminator<IGetGoalCandidateRuleIds, IMakeResolutionLineage, IRemoveHead, \
                                   IDeactivateCandidate>

PNS_GOAL_CANDIDATES_ELIMINATOR_TEMPLATE
PNS_GOAL_CANDIDATES_ELIMINATOR::pns_goal_candidates_eliminator(
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
    IMakeResolutionLineage& make_resolution_lineage,
    IRemoveHead& remove_head,
    IDeactivateCandidate& deactivate_candidate)
    : get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , make_resolution_lineage_(make_resolution_lineage)
    , remove_head_(remove_head)
    , deactivate_candidate_(deactivate_candidate) {}

PNS_GOAL_CANDIDATES_ELIMINATOR_TEMPLATE
void PNS_GOAL_CANDIDATES_ELIMINATOR::eliminate_candidates(const goal_lineage* gl) {
    const auto candidates = get_goal_candidate_rule_ids_.get(gl).copy();
    auto candidate_it = candidates.iterate();
    while (!candidate_it.done()) {
        candidate_it.resume();
        if (!candidate_it.has_yield())
            continue;
        const resolution_lineage* rl =
            make_resolution_lineage_.make_resolution_lineage(gl, candidate_it.consume_yield());
        remove_head_.remove_head(rl);
        deactivate_candidate_.deactivate(rl);
    }
}

#undef PNS_GOAL_CANDIDATES_ELIMINATOR
#undef PNS_GOAL_CANDIDATES_ELIMINATOR_TEMPLATE

#endif
