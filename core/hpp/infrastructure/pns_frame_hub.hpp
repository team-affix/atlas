#ifndef PNS_FRAME_HUB_HPP
#define PNS_FRAME_HUB_HPP

// Pushes a frame on every store a turn changes, and pops them in the reverse order. Lineages are pushed first and
// popped last, so no store is undone after the lineages it was made with are forgotten.
template<typename IPushLineageFrame,
         typename IPopLineageFrame,
         typename IPushSolverFrameDepthFrame,
         typename IPopSolverFrameDepthFrame,
         typename IPushGoalExprFrame,
         typename IPopGoalExprFrame,
         typename IPushGoalCandidateRulesFrame,
         typename IPopGoalCandidateRulesFrame,
         typename IPushChosenGoalCandidatesFrame,
         typename IPopChosenGoalCandidatesFrame,
         typename IPushUnitGoalsFrame,
         typename IPopUnitGoalsFrame,
         typename IPushCandidateFrameOffsetsFrame,
         typename IPopCandidateFrameOffsetsFrame,
         typename IPushFrameBumpAllocatorFrame,
         typename IPopFrameBumpAllocatorFrame,
         typename IPushEliminationBacklogFrame,
         typename IPopEliminationBacklogFrame,
         typename IPushActiveGoalsFrame,
         typename IPopActiveGoalsFrame,
         typename IPushBindMapFrame,
         typename IPopBindMapFrame,
         typename IPushBindingLogFrame,
         typename IPopBindingLogFrame,
         typename IPushMhuFrame,
         typename IPopMhuFrame,
         typename IPushBindingOwnersFrame,
         typename IPopBindingOwnersFrame,
         typename IPushResolutionNodesFrame,
         typename IPopResolutionNodesFrame,
         typename IPushResolutionUnificationsFrame,
         typename IPopResolutionUnificationsFrame,
         typename IPushGoalClashesFrame,
         typename IPopGoalClashesFrame,
         typename IPushGoalNogoodEliminationsFrame,
         typename IPopGoalNogoodEliminationsFrame,
         typename IPushTurnRecordsFrame,
         typename IPopTurnRecordsFrame,
         typename IPushDecisionCountFrame,
         typename IPopDecisionCountFrame,
         typename IPushPathFrame,
         typename IPopPathFrame>
struct pns_frame_hub {
    pns_frame_hub(IPushLineageFrame& push_lineage_frame,
                  IPopLineageFrame& pop_lineage_frame,
                  IPushSolverFrameDepthFrame& push_solver_frame_depth_frame,
                  IPopSolverFrameDepthFrame& pop_solver_frame_depth_frame,
                  IPushGoalExprFrame& push_goal_expr_frame,
                  IPopGoalExprFrame& pop_goal_expr_frame,
                  IPushGoalCandidateRulesFrame& push_goal_candidate_rules_frame,
                  IPopGoalCandidateRulesFrame& pop_goal_candidate_rules_frame,
                  IPushChosenGoalCandidatesFrame& push_chosen_goal_candidates_frame,
                  IPopChosenGoalCandidatesFrame& pop_chosen_goal_candidates_frame,
                  IPushUnitGoalsFrame& push_unit_goals_frame,
                  IPopUnitGoalsFrame& pop_unit_goals_frame,
                  IPushCandidateFrameOffsetsFrame& push_candidate_frame_offsets_frame,
                  IPopCandidateFrameOffsetsFrame& pop_candidate_frame_offsets_frame,
                  IPushFrameBumpAllocatorFrame& push_frame_bump_allocator_frame,
                  IPopFrameBumpAllocatorFrame& pop_frame_bump_allocator_frame,
                  IPushEliminationBacklogFrame& push_elimination_backlog_frame,
                  IPopEliminationBacklogFrame& pop_elimination_backlog_frame,
                  IPushActiveGoalsFrame& push_active_goals_frame,
                  IPopActiveGoalsFrame& pop_active_goals_frame,
                  IPushBindMapFrame& push_bind_map_frame,
                  IPopBindMapFrame& pop_bind_map_frame,
                  IPushBindingLogFrame& push_binding_log_frame,
                  IPopBindingLogFrame& pop_binding_log_frame,
                  IPushMhuFrame& push_mhu_frame,
                  IPopMhuFrame& pop_mhu_frame,
                  IPushBindingOwnersFrame& push_binding_owners_frame,
                  IPopBindingOwnersFrame& pop_binding_owners_frame,
                  IPushResolutionNodesFrame& push_resolution_nodes_frame,
                  IPopResolutionNodesFrame& pop_resolution_nodes_frame,
                  IPushResolutionUnificationsFrame& push_resolution_unifications_frame,
                  IPopResolutionUnificationsFrame& pop_resolution_unifications_frame,
                  IPushGoalClashesFrame& push_goal_clashes_frame,
                  IPopGoalClashesFrame& pop_goal_clashes_frame,
                  IPushGoalNogoodEliminationsFrame& push_goal_nogood_eliminations_frame,
                  IPopGoalNogoodEliminationsFrame& pop_goal_nogood_eliminations_frame,
                  IPushTurnRecordsFrame& push_turn_records_frame,
                  IPopTurnRecordsFrame& pop_turn_records_frame,
                  IPushDecisionCountFrame& push_decision_count_frame,
                  IPopDecisionCountFrame& pop_decision_count_frame,
                  IPushPathFrame& push_path_frame,
                  IPopPathFrame& pop_path_frame);
    void push_frame();
    void pop_frame();

private:
    IPushLineageFrame& push_lineage_frame_;
    IPopLineageFrame& pop_lineage_frame_;
    IPushSolverFrameDepthFrame& push_solver_frame_depth_frame_;
    IPopSolverFrameDepthFrame& pop_solver_frame_depth_frame_;
    IPushGoalExprFrame& push_goal_expr_frame_;
    IPopGoalExprFrame& pop_goal_expr_frame_;
    IPushGoalCandidateRulesFrame& push_goal_candidate_rules_frame_;
    IPopGoalCandidateRulesFrame& pop_goal_candidate_rules_frame_;
    IPushChosenGoalCandidatesFrame& push_chosen_goal_candidates_frame_;
    IPopChosenGoalCandidatesFrame& pop_chosen_goal_candidates_frame_;
    IPushUnitGoalsFrame& push_unit_goals_frame_;
    IPopUnitGoalsFrame& pop_unit_goals_frame_;
    IPushCandidateFrameOffsetsFrame& push_candidate_frame_offsets_frame_;
    IPopCandidateFrameOffsetsFrame& pop_candidate_frame_offsets_frame_;
    IPushFrameBumpAllocatorFrame& push_frame_bump_allocator_frame_;
    IPopFrameBumpAllocatorFrame& pop_frame_bump_allocator_frame_;
    IPushEliminationBacklogFrame& push_elimination_backlog_frame_;
    IPopEliminationBacklogFrame& pop_elimination_backlog_frame_;
    IPushActiveGoalsFrame& push_active_goals_frame_;
    IPopActiveGoalsFrame& pop_active_goals_frame_;
    IPushBindMapFrame& push_bind_map_frame_;
    IPopBindMapFrame& pop_bind_map_frame_;
    IPushBindingLogFrame& push_binding_log_frame_;
    IPopBindingLogFrame& pop_binding_log_frame_;
    IPushMhuFrame& push_mhu_frame_;
    IPopMhuFrame& pop_mhu_frame_;
    IPushBindingOwnersFrame& push_binding_owners_frame_;
    IPopBindingOwnersFrame& pop_binding_owners_frame_;
    IPushResolutionNodesFrame& push_resolution_nodes_frame_;
    IPopResolutionNodesFrame& pop_resolution_nodes_frame_;
    IPushResolutionUnificationsFrame& push_resolution_unifications_frame_;
    IPopResolutionUnificationsFrame& pop_resolution_unifications_frame_;
    IPushGoalClashesFrame& push_goal_clashes_frame_;
    IPopGoalClashesFrame& pop_goal_clashes_frame_;
    IPushGoalNogoodEliminationsFrame& push_goal_nogood_eliminations_frame_;
    IPopGoalNogoodEliminationsFrame& pop_goal_nogood_eliminations_frame_;
    IPushTurnRecordsFrame& push_turn_records_frame_;
    IPopTurnRecordsFrame& pop_turn_records_frame_;
    IPushDecisionCountFrame& push_decision_count_frame_;
    IPopDecisionCountFrame& pop_decision_count_frame_;
    IPushPathFrame& push_path_frame_;
    IPopPathFrame& pop_path_frame_;
};

#define PNS_FRAME_HUB_TEMPLATE \
    template<typename IPushLineageFrame, typename IPopLineageFrame, typename IPushSolverFrameDepthFrame, \
             typename IPopSolverFrameDepthFrame, typename IPushGoalExprFrame, \
             typename IPopGoalExprFrame, typename IPushGoalCandidateRulesFrame, \
             typename IPopGoalCandidateRulesFrame, typename IPushChosenGoalCandidatesFrame, \
             typename IPopChosenGoalCandidatesFrame, typename IPushUnitGoalsFrame, typename IPopUnitGoalsFrame, \
             typename IPushCandidateFrameOffsetsFrame, typename IPopCandidateFrameOffsetsFrame, \
             typename IPushFrameBumpAllocatorFrame, typename IPopFrameBumpAllocatorFrame, \
             typename IPushEliminationBacklogFrame, typename IPopEliminationBacklogFrame, \
             typename IPushActiveGoalsFrame, typename IPopActiveGoalsFrame, typename IPushBindMapFrame, \
             typename IPopBindMapFrame, typename IPushBindingLogFrame, typename IPopBindingLogFrame, \
             typename IPushMhuFrame, typename IPopMhuFrame, \
             typename IPushBindingOwnersFrame, typename IPopBindingOwnersFrame, \
             typename IPushResolutionNodesFrame, typename IPopResolutionNodesFrame, \
             typename IPushResolutionUnificationsFrame, typename IPopResolutionUnificationsFrame, \
             typename IPushGoalClashesFrame, typename IPopGoalClashesFrame, \
             typename IPushGoalNogoodEliminationsFrame, typename IPopGoalNogoodEliminationsFrame, \
             typename IPushTurnRecordsFrame, typename IPopTurnRecordsFrame, typename IPushDecisionCountFrame, \
             typename IPopDecisionCountFrame, typename IPushPathFrame, typename IPopPathFrame>
#define PNS_FRAME_HUB \
    pns_frame_hub<IPushLineageFrame, IPopLineageFrame, IPushSolverFrameDepthFrame, IPopSolverFrameDepthFrame, \
                  IPushGoalExprFrame, IPopGoalExprFrame, \
                  IPushGoalCandidateRulesFrame, IPopGoalCandidateRulesFrame, IPushChosenGoalCandidatesFrame, \
                  IPopChosenGoalCandidatesFrame, IPushUnitGoalsFrame, IPopUnitGoalsFrame, \
                  IPushCandidateFrameOffsetsFrame, IPopCandidateFrameOffsetsFrame, IPushFrameBumpAllocatorFrame, \
                  IPopFrameBumpAllocatorFrame, IPushEliminationBacklogFrame, IPopEliminationBacklogFrame, \
                  IPushActiveGoalsFrame, IPopActiveGoalsFrame, IPushBindMapFrame, IPopBindMapFrame, \
                  IPushBindingLogFrame, IPopBindingLogFrame, IPushMhuFrame, IPopMhuFrame, IPushBindingOwnersFrame, \
                  IPopBindingOwnersFrame, IPushResolutionNodesFrame, IPopResolutionNodesFrame, \
                  IPushResolutionUnificationsFrame, IPopResolutionUnificationsFrame, IPushGoalClashesFrame, \
                  IPopGoalClashesFrame, \
                  IPushGoalNogoodEliminationsFrame, IPopGoalNogoodEliminationsFrame, IPushTurnRecordsFrame, \
                  IPopTurnRecordsFrame, IPushDecisionCountFrame, IPopDecisionCountFrame, IPushPathFrame, \
                  IPopPathFrame>

PNS_FRAME_HUB_TEMPLATE
PNS_FRAME_HUB::pns_frame_hub(IPushLineageFrame& push_lineage_frame,
                             IPopLineageFrame& pop_lineage_frame,
                             IPushSolverFrameDepthFrame& push_solver_frame_depth_frame,
                             IPopSolverFrameDepthFrame& pop_solver_frame_depth_frame,
                             IPushGoalExprFrame& push_goal_expr_frame,
                             IPopGoalExprFrame& pop_goal_expr_frame,
                             IPushGoalCandidateRulesFrame& push_goal_candidate_rules_frame,
                             IPopGoalCandidateRulesFrame& pop_goal_candidate_rules_frame,
                             IPushChosenGoalCandidatesFrame& push_chosen_goal_candidates_frame,
                             IPopChosenGoalCandidatesFrame& pop_chosen_goal_candidates_frame,
                             IPushUnitGoalsFrame& push_unit_goals_frame,
                             IPopUnitGoalsFrame& pop_unit_goals_frame,
                             IPushCandidateFrameOffsetsFrame& push_candidate_frame_offsets_frame,
                             IPopCandidateFrameOffsetsFrame& pop_candidate_frame_offsets_frame,
                             IPushFrameBumpAllocatorFrame& push_frame_bump_allocator_frame,
                             IPopFrameBumpAllocatorFrame& pop_frame_bump_allocator_frame,
                             IPushEliminationBacklogFrame& push_elimination_backlog_frame,
                             IPopEliminationBacklogFrame& pop_elimination_backlog_frame,
                             IPushActiveGoalsFrame& push_active_goals_frame,
                             IPopActiveGoalsFrame& pop_active_goals_frame,
                             IPushBindMapFrame& push_bind_map_frame,
                             IPopBindMapFrame& pop_bind_map_frame,
                             IPushBindingLogFrame& push_binding_log_frame,
                             IPopBindingLogFrame& pop_binding_log_frame,
                             IPushMhuFrame& push_mhu_frame,
                             IPopMhuFrame& pop_mhu_frame,
                             IPushBindingOwnersFrame& push_binding_owners_frame,
                             IPopBindingOwnersFrame& pop_binding_owners_frame,
                             IPushResolutionNodesFrame& push_resolution_nodes_frame,
                             IPopResolutionNodesFrame& pop_resolution_nodes_frame,
                             IPushResolutionUnificationsFrame& push_resolution_unifications_frame,
                             IPopResolutionUnificationsFrame& pop_resolution_unifications_frame,
                             IPushGoalClashesFrame& push_goal_clashes_frame,
                             IPopGoalClashesFrame& pop_goal_clashes_frame,
                             IPushGoalNogoodEliminationsFrame& push_goal_nogood_eliminations_frame,
                             IPopGoalNogoodEliminationsFrame& pop_goal_nogood_eliminations_frame,
                             IPushTurnRecordsFrame& push_turn_records_frame,
                             IPopTurnRecordsFrame& pop_turn_records_frame,
                             IPushDecisionCountFrame& push_decision_count_frame,
                             IPopDecisionCountFrame& pop_decision_count_frame,
                             IPushPathFrame& push_path_frame,
                             IPopPathFrame& pop_path_frame)
    : push_lineage_frame_(push_lineage_frame)
    , pop_lineage_frame_(pop_lineage_frame)
    , push_solver_frame_depth_frame_(push_solver_frame_depth_frame)
    , pop_solver_frame_depth_frame_(pop_solver_frame_depth_frame)
    , push_goal_expr_frame_(push_goal_expr_frame)
    , pop_goal_expr_frame_(pop_goal_expr_frame)
    , push_goal_candidate_rules_frame_(push_goal_candidate_rules_frame)
    , pop_goal_candidate_rules_frame_(pop_goal_candidate_rules_frame)
    , push_chosen_goal_candidates_frame_(push_chosen_goal_candidates_frame)
    , pop_chosen_goal_candidates_frame_(pop_chosen_goal_candidates_frame)
    , push_unit_goals_frame_(push_unit_goals_frame)
    , pop_unit_goals_frame_(pop_unit_goals_frame)
    , push_candidate_frame_offsets_frame_(push_candidate_frame_offsets_frame)
    , pop_candidate_frame_offsets_frame_(pop_candidate_frame_offsets_frame)
    , push_frame_bump_allocator_frame_(push_frame_bump_allocator_frame)
    , pop_frame_bump_allocator_frame_(pop_frame_bump_allocator_frame)
    , push_elimination_backlog_frame_(push_elimination_backlog_frame)
    , pop_elimination_backlog_frame_(pop_elimination_backlog_frame)
    , push_active_goals_frame_(push_active_goals_frame)
    , pop_active_goals_frame_(pop_active_goals_frame)
    , push_bind_map_frame_(push_bind_map_frame)
    , pop_bind_map_frame_(pop_bind_map_frame)
    , push_binding_log_frame_(push_binding_log_frame)
    , pop_binding_log_frame_(pop_binding_log_frame)
    , push_mhu_frame_(push_mhu_frame)
    , pop_mhu_frame_(pop_mhu_frame)
    , push_binding_owners_frame_(push_binding_owners_frame)
    , pop_binding_owners_frame_(pop_binding_owners_frame)
    , push_resolution_nodes_frame_(push_resolution_nodes_frame)
    , pop_resolution_nodes_frame_(pop_resolution_nodes_frame)
    , push_resolution_unifications_frame_(push_resolution_unifications_frame)
    , pop_resolution_unifications_frame_(pop_resolution_unifications_frame)
    , push_goal_clashes_frame_(push_goal_clashes_frame)
    , pop_goal_clashes_frame_(pop_goal_clashes_frame)
    , push_goal_nogood_eliminations_frame_(push_goal_nogood_eliminations_frame)
    , pop_goal_nogood_eliminations_frame_(pop_goal_nogood_eliminations_frame)
    , push_turn_records_frame_(push_turn_records_frame)
    , pop_turn_records_frame_(pop_turn_records_frame)
    , push_decision_count_frame_(push_decision_count_frame)
    , pop_decision_count_frame_(pop_decision_count_frame)
    , push_path_frame_(push_path_frame)
    , pop_path_frame_(pop_path_frame) {}

PNS_FRAME_HUB_TEMPLATE
void PNS_FRAME_HUB::push_frame() {
    push_lineage_frame_.push_frame();
    push_solver_frame_depth_frame_.push_frame();
    push_goal_expr_frame_.push_frame();
    push_goal_candidate_rules_frame_.push_frame();
    push_chosen_goal_candidates_frame_.push_frame();
    push_unit_goals_frame_.push_frame();
    push_candidate_frame_offsets_frame_.push_frame();
    push_frame_bump_allocator_frame_.push_frame();
    push_elimination_backlog_frame_.push_frame();
    push_active_goals_frame_.push_frame();
    push_bind_map_frame_.push_frame();
    push_binding_log_frame_.push_frame();
    push_mhu_frame_.push_frame();
    push_binding_owners_frame_.push_frame();
    push_resolution_nodes_frame_.push_frame();
    push_resolution_unifications_frame_.push_frame();
    push_goal_clashes_frame_.push_frame();
    push_goal_nogood_eliminations_frame_.push_frame();
    push_turn_records_frame_.push_frame();
    push_decision_count_frame_.push_frame();
    push_path_frame_.push_frame();
}

PNS_FRAME_HUB_TEMPLATE
void PNS_FRAME_HUB::pop_frame() {
    pop_path_frame_.pop_frame();
    pop_decision_count_frame_.pop_frame();
    pop_turn_records_frame_.pop_frame();
    pop_goal_nogood_eliminations_frame_.pop_frame();
    pop_goal_clashes_frame_.pop_frame();
    pop_resolution_unifications_frame_.pop_frame();
    pop_resolution_nodes_frame_.pop_frame();
    pop_binding_owners_frame_.pop_frame();
    pop_mhu_frame_.pop_frame();
    pop_binding_log_frame_.pop_frame();
    pop_bind_map_frame_.pop_frame();
    pop_active_goals_frame_.pop_frame();
    pop_elimination_backlog_frame_.pop_frame();
    pop_frame_bump_allocator_frame_.pop_frame();
    pop_candidate_frame_offsets_frame_.pop_frame();
    pop_unit_goals_frame_.pop_frame();
    pop_chosen_goal_candidates_frame_.pop_frame();
    pop_goal_candidate_rules_frame_.pop_frame();
    pop_goal_expr_frame_.pop_frame();
    pop_solver_frame_depth_frame_.pop_frame();
    pop_lineage_frame_.pop_frame();
}

#undef PNS_FRAME_HUB
#undef PNS_FRAME_HUB_TEMPLATE

#endif
