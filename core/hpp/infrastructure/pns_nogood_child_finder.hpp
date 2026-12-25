#ifndef PNS_NOGOOD_CHILD_FINDER_HPP
#define PNS_NOGOOD_CHILD_FINDER_HPP

#include "infrastructure/coroutine.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_nogood_child.hpp"
#include "value_objects/pns_path.hpp"

// Streams the candidates of a goal whose child path from the current one is a nogood. It walks a copy of the goal's
// candidates, so the consumer may eliminate each one as it is yielded. A candidate whose lineage was never made, or was
// forgotten, has no child path, since interning a path keeps its lineage.
template<typename IGetGoalCandidateRuleIds, typename IFindResolutionLineage, typename IGetCurrentPath,
         typename IFindPath, typename IFindNogood>
struct pns_nogood_child_finder {
    pns_nogood_child_finder(IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                            IFindResolutionLineage& find_resolution_lineage,
                            IGetCurrentPath& get_current_path,
                            IFindPath& find_path,
                            IFindNogood& find_nogood);
    coroutine<pns_nogood_child, void> find_nogood_children(const goal_lineage* gl);

private:
    IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    IFindResolutionLineage& find_resolution_lineage_;
    IGetCurrentPath& get_current_path_;
    IFindPath& find_path_;
    IFindNogood& find_nogood_;
};

#define PNS_NOGOOD_CHILD_FINDER_TEMPLATE                                                                   \
    template<typename IGetGoalCandidateRuleIds, typename IFindResolutionLineage, typename IGetCurrentPath, \
             typename IFindPath, typename IFindNogood>
#define PNS_NOGOOD_CHILD_FINDER                                                                            \
    pns_nogood_child_finder<IGetGoalCandidateRuleIds, IFindResolutionLineage, IGetCurrentPath, IFindPath, \
                            IFindNogood>

PNS_NOGOOD_CHILD_FINDER_TEMPLATE
PNS_NOGOOD_CHILD_FINDER::pns_nogood_child_finder(IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                                                 IFindResolutionLineage& find_resolution_lineage,
                                                 IGetCurrentPath& get_current_path,
                                                 IFindPath& find_path,
                                                 IFindNogood& find_nogood)
    : get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , find_resolution_lineage_(find_resolution_lineage)
    , get_current_path_(get_current_path)
    , find_path_(find_path)
    , find_nogood_(find_nogood) {}

PNS_NOGOOD_CHILD_FINDER_TEMPLATE
coroutine<pns_nogood_child, void> PNS_NOGOOD_CHILD_FINDER::find_nogood_children(const goal_lineage* gl) {
    const pns_path* current = get_current_path_.current();
    const auto candidates = get_goal_candidate_rule_ids_.get(gl).copy();
    auto candidate_it = candidates.iterate();
    while (!candidate_it.done()) {
        candidate_it.resume();
        if (!candidate_it.has_yield())
            continue;
        const resolution_lineage* rl =
            find_resolution_lineage_.find_resolution_lineage(gl, candidate_it.consume_yield());
        if (rl == nullptr)
            continue;
        const pns_path* child = find_path_.find_path(current, rl);
        if (child == nullptr)
            continue;
        if (find_nogood_.find_nogood(child) == nullptr)
            continue;
        co_yield pns_nogood_child{.resolution = rl, .node = child};
    }
}

#undef PNS_NOGOOD_CHILD_FINDER
#undef PNS_NOGOOD_CHILD_FINDER_TEMPLATE

#endif
