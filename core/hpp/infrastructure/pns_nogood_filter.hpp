#ifndef PNS_NOGOOD_FILTER_HPP
#define PNS_NOGOOD_FILTER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Eliminates the candidates of a goal whose child path from the current one is a nogood: drops each one's unification
// head, deactivates it, and records the nogood that eliminated it against the goal.
template<typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IGetCurrentPath,
         typename IFindPath, typename IFindNogood, typename IRemoveHead, typename IDeactivateCandidate,
         typename IAddNogoodElimination>
struct pns_nogood_filter {
    pns_nogood_filter(IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                      IMakeResolutionLineage& make_resolution_lineage,
                      IGetCurrentPath& get_current_path,
                      IFindPath& find_path,
                      IFindNogood& find_nogood,
                      IRemoveHead& remove_head,
                      IDeactivateCandidate& deactivate_candidate,
                      IAddNogoodElimination& add_nogood_elimination);
    void filter_nogoods(const goal_lineage* gl);

private:
    IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IGetCurrentPath& get_current_path_;
    IFindPath& find_path_;
    IFindNogood& find_nogood_;
    IRemoveHead& remove_head_;
    IDeactivateCandidate& deactivate_candidate_;
    IAddNogoodElimination& add_nogood_elimination_;
};

#define PNS_NOGOOD_FILTER_TEMPLATE                                                                         \
    template<typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IGetCurrentPath, \
             typename IFindPath, typename IFindNogood, typename IRemoveHead, typename IDeactivateCandidate, \
             typename IAddNogoodElimination>
#define PNS_NOGOOD_FILTER                                                                                  \
    pns_nogood_filter<IGetGoalCandidateRuleIds, IMakeResolutionLineage, IGetCurrentPath, IFindPath, IFindNogood, \
                      IRemoveHead, IDeactivateCandidate, IAddNogoodElimination>

PNS_NOGOOD_FILTER_TEMPLATE
PNS_NOGOOD_FILTER::pns_nogood_filter(IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                                     IMakeResolutionLineage& make_resolution_lineage,
                                     IGetCurrentPath& get_current_path,
                                     IFindPath& find_path,
                                     IFindNogood& find_nogood,
                                     IRemoveHead& remove_head,
                                     IDeactivateCandidate& deactivate_candidate,
                                     IAddNogoodElimination& add_nogood_elimination)
    : get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , make_resolution_lineage_(make_resolution_lineage)
    , get_current_path_(get_current_path)
    , find_path_(find_path)
    , find_nogood_(find_nogood)
    , remove_head_(remove_head)
    , deactivate_candidate_(deactivate_candidate)
    , add_nogood_elimination_(add_nogood_elimination) {}

PNS_NOGOOD_FILTER_TEMPLATE
void PNS_NOGOOD_FILTER::filter_nogoods(const goal_lineage* gl) {
    const pns_path* current = get_current_path_.current();
    const auto candidates = get_goal_candidate_rule_ids_.get(gl).copy();
    auto candidate_it = candidates.iterate();
    while (!candidate_it.done()) {
        candidate_it.resume();
        if (!candidate_it.has_yield())
            continue;
        const resolution_lineage* rl =
            make_resolution_lineage_.make_resolution_lineage(gl, candidate_it.consume_yield());
        const pns_path* child = find_path_.find_path(current, rl);
        if (child == nullptr)
            continue;
        if (find_nogood_.find_nogood(child) == nullptr)
            continue;
        remove_head_.remove_head(rl);
        deactivate_candidate_.deactivate(rl);
        add_nogood_elimination_.add_nogood_elimination(gl, child);
    }
}

#undef PNS_NOGOOD_FILTER
#undef PNS_NOGOOD_FILTER_TEMPLATE

#endif
