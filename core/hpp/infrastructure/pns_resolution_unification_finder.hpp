#ifndef PNS_RESOLUTION_UNIFICATION_FINDER_HPP
#define PNS_RESOLUTION_UNIFICATION_FINDER_HPP

#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_resolution_unification.hpp"
#include "value_objects/rule.hpp"

// Finds what a resolution unifies: its goal's expression and its rule's head, framed at the candidate's offset.
template<typename IGetGoalExpr, typename IGetRule, typename IGetCandidateFrameOffset>
struct pns_resolution_unification_finder {
    pns_resolution_unification_finder(IGetGoalExpr& get_goal_expr,
                                      IGetRule& get_rule,
                                      IGetCandidateFrameOffset& get_candidate_frame_offset);
    pns_resolution_unification find_resolution_unification(const resolution_lineage* rl) const;

private:
    IGetGoalExpr& get_goal_expr_;
    IGetRule& get_rule_;
    IGetCandidateFrameOffset& get_candidate_frame_offset_;
};

#define PNS_RESOLUTION_UNIFICATION_FINDER_TEMPLATE \
    template<typename IGetGoalExpr, typename IGetRule, typename IGetCandidateFrameOffset>
#define PNS_RESOLUTION_UNIFICATION_FINDER \
    pns_resolution_unification_finder<IGetGoalExpr, IGetRule, IGetCandidateFrameOffset>

PNS_RESOLUTION_UNIFICATION_FINDER_TEMPLATE
PNS_RESOLUTION_UNIFICATION_FINDER::pns_resolution_unification_finder(IGetGoalExpr& get_goal_expr,
                                                                     IGetRule& get_rule,
                                                                     IGetCandidateFrameOffset& get_candidate_frame_offset)
    : get_goal_expr_(get_goal_expr)
    , get_rule_(get_rule)
    , get_candidate_frame_offset_(get_candidate_frame_offset) {}

PNS_RESOLUTION_UNIFICATION_FINDER_TEMPLATE
pns_resolution_unification PNS_RESOLUTION_UNIFICATION_FINDER::find_resolution_unification(
    const resolution_lineage* rl) const {
    return pns_resolution_unification{
        .goal = get_goal_expr_.get(rl->parent),
        .head = framed_expr{get_rule_.get_rule(rl->idx)->head, get_candidate_frame_offset_.get(rl)}};
}

#undef PNS_RESOLUTION_UNIFICATION_FINDER
#undef PNS_RESOLUTION_UNIFICATION_FINDER_TEMPLATE

#endif
