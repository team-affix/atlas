#ifndef PNS_UNIFICATION_RECORDING_NODE_RECORDER_HPP
#define PNS_UNIFICATION_RECORDING_NODE_RECORDER_HPP

#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"

// Fills the episode's slot for recording a resolution's path node: records the goal and head the resolution unifies
// against the node, then records the node.
template<typename IGetGoalExpr, typename IGetRule, typename IGetCandidateFrameOffset, typename IRecordUnification,
         typename IRecordNode>
struct pns_unification_recording_node_recorder {
    pns_unification_recording_node_recorder(IGetGoalExpr& get_goal_expr,
                                            IGetRule& get_rule,
                                            IGetCandidateFrameOffset& get_candidate_frame_offset,
                                            IRecordUnification& record_unification,
                                            IRecordNode& record_node);
    void record_node(const resolution_lineage* rl, const pns_path* node);

private:
    IGetGoalExpr& get_goal_expr_;
    IGetRule& get_rule_;
    IGetCandidateFrameOffset& get_candidate_frame_offset_;
    IRecordUnification& record_unification_;
    IRecordNode& record_node_;
};

#define PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE                                                    \
    template<typename IGetGoalExpr, typename IGetRule, typename IGetCandidateFrameOffset,                 \
             typename IRecordUnification, typename IRecordNode>
#define PNS_UNIFICATION_RECORDING_NODE_RECORDER                                                             \
    pns_unification_recording_node_recorder<IGetGoalExpr, IGetRule, IGetCandidateFrameOffset,            \
                                            IRecordUnification, IRecordNode>

PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE
PNS_UNIFICATION_RECORDING_NODE_RECORDER::pns_unification_recording_node_recorder(
    IGetGoalExpr& get_goal_expr,
    IGetRule& get_rule,
    IGetCandidateFrameOffset& get_candidate_frame_offset,
    IRecordUnification& record_unification,
    IRecordNode& record_node)
    : get_goal_expr_(get_goal_expr)
    , get_rule_(get_rule)
    , get_candidate_frame_offset_(get_candidate_frame_offset)
    , record_unification_(record_unification)
    , record_node_(record_node) {}

PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE
void PNS_UNIFICATION_RECORDING_NODE_RECORDER::record_node(const resolution_lineage* rl, const pns_path* node) {
    const framed_expr goal = get_goal_expr_.get(rl->parent);
    const framed_expr head{get_rule_.get_rule(rl->idx)->head, get_candidate_frame_offset_.get(rl)};
    record_unification_.record_unification(node, pns_resolution_unification{.goal = goal, .head = head});
    record_node_.record_node(rl, node);
}

#undef PNS_UNIFICATION_RECORDING_NODE_RECORDER
#undef PNS_UNIFICATION_RECORDING_NODE_RECORDER_TEMPLATE

#endif
