#include "infrastructure/dbuct_pns_berkelium_manifest.hpp"

dbuct_pns_berkelium_manifest::dbuct_pns_berkelium_manifest(
    db& database,
    initial_goal_exprs& initial_goals,
    uint32_t initial_frame_offset,
    size_t frontier_budget,
    uint32_t random_seed,
    double exploration_constant,
    double grant_k,
    pns_goal_chooser_weights goal_chooser_weights,
    const guide_store& guides_in_order,
    const function_store& functions)
    : globalizer_()
    , shared_bind_map_(globalizer_)
    , binding_log_(globalizer_)
    , shared_binder_(binding_log_, shared_bind_map_)
    , local_bind_map_factory_(globalizer_)
    , local_bind_map_pool_()
    , unifier_factory_(globalizer_)
    , lineage_pool_()
    , ra_rule_id_set_factory_()
    , active_goals_()
    , goal_exprs_()
    , expr_querier_(database, database)
    , querier_(goal_exprs_, expr_querier_)
    , goal_candidate_rules_(ra_rule_id_set_factory_)
    , unit_goals_()
    , candidate_frame_offsets_()
    , chosen_goal_candidates_()
    , expr_pool_()
    , frame_allocator_(initial_frame_offset)
    , elimination_backlog_()
    , solver_frame_depth_tracker_()
    , path_pool_()
    , nogood_store_()
    , goal_choice_cache_()
    , frontier_budget_(frontier_budget)
    , path_cursor_()
    , decision_counter_()
    , binding_owners_()
    , resolution_nodes_()
    , resolution_unifications_()
    , goal_clashes_()
    , goal_nogood_eliminations_()
    , turn_records_()
    , head_elimination_counts_()
    , representative_collector_(shared_bind_map_, globalizer_)
    , shared_representatives_(goal_exprs_, representative_collector_)
    , shared_degree_finder_(shared_representatives_, shared_representatives_)
    , tracking_active_goals_(active_goals_, shared_representatives_, shared_representatives_, active_goals_)
    , owner_recording_binder_(path_cursor_, binding_owners_, shared_binder_)
    , tracking_binder_(owner_recording_binder_, shared_representatives_)
    , mhu_(tracking_binder_, shared_bind_map_, lineage_pool_, expr_pool_, globalizer_,
           local_bind_map_pool_, local_bind_map_pool_, local_bind_map_pool_,
           local_bind_map_factory_, unifier_factory_, goal_candidate_rules_)
    , hub_(lineage_pool_, lineage_pool_,
           solver_frame_depth_tracker_, solver_frame_depth_tracker_,
           goal_exprs_, goal_exprs_,
           goal_candidate_rules_, goal_candidate_rules_,
           chosen_goal_candidates_, chosen_goal_candidates_,
           unit_goals_, unit_goals_,
           candidate_frame_offsets_, candidate_frame_offsets_,
           frame_allocator_, frame_allocator_,
           elimination_backlog_, elimination_backlog_,
           active_goals_, active_goals_,
           shared_bind_map_, shared_bind_map_,
           binding_log_, binding_log_,
           mhu_, mhu_,
           binding_owners_, binding_owners_,
           resolution_nodes_, resolution_nodes_,
           resolution_unifications_, resolution_unifications_,
           goal_clashes_, goal_clashes_,
           goal_nogood_eliminations_, goal_nogood_eliminations_,
           turn_records_, turn_records_,
           decision_counter_, decision_counter_,
           path_cursor_, path_cursor_)
    , statistics_hub_(hub_, hub_, head_elimination_counts_, head_elimination_counts_, shared_representatives_,
                      shared_representatives_)
    , rng_(random_seed)
    , dbuct_visits_table_()
    , dbuct_value_table_()
    , mcts_root_tree_node_()
    , dbuct_(dbuct_visits_table_, dbuct_visits_table_,
             dbuct_value_table_, dbuct_value_table_,
             rng_, exploration_constant, grant_k,
             mcts_root_tree_node_.get_mcts_root_node())
    , clash_recording_head_adder_(mhu_, path_cursor_, goal_clashes_)
    , get_resolution_rule_(database)
    , conflict_detector_(goal_candidate_rules_)
    , conflict_goal_recorder_(conflict_detector_)
    , unit_goal_detector_(goal_candidate_rules_)
    , solution_detector_(active_goals_)
    , goal_activator_(goal_exprs_, goal_candidate_rules_, tracking_active_goals_, candidate_frame_offsets_,
                      get_resolution_rule_)
    , goal_deactivator_(goal_exprs_, goal_candidate_rules_, tracking_active_goals_)
    , candidate_deactivator_(candidate_frame_offsets_, goal_candidate_rules_)
    , head_elimination_counting_deactivator_(head_elimination_counts_, candidate_deactivator_)
    , survivor_counting_linker_(goal_candidate_rules_, head_elimination_counts_)
    , candidate_activator_(frame_allocator_, candidate_frame_offsets_, clash_recording_head_adder_,
                           elimination_backlog_, goal_exprs_, database, survivor_counting_linker_)
    , candidate_counting_activator_(head_elimination_counts_, candidate_activator_)
    , elimination_router_(goal_candidate_rules_, active_goals_, elimination_backlog_,
                          head_elimination_counting_deactivator_)
    , unification_finder_(goal_exprs_, database, candidate_frame_offsets_)
    , clash_recording_router_(unification_finder_, elimination_router_, path_cursor_, goal_clashes_)
    , get_unit_resolution_(goal_candidate_rules_, lineage_pool_)
    , make_initial_goal_lineage_(lineage_pool_)
    , initial_goal_activator_(initial_goals, make_initial_goal_lineage_, goal_exprs_, goal_candidate_rules_,
                              tracking_active_goals_)
    , goal_candidates_deactivator_(goal_candidate_rules_, lineage_pool_, candidate_deactivator_)
    , goal_candidates_activator_(querier_, lineage_pool_, candidate_counting_activator_, conflict_goal_recorder_,
                                 unit_goal_detector_, unit_goals_)
    , subgoals_activator_(lineage_pool_, goal_activator_, database, goal_candidates_activator_)
    , initial_goals_activator_(initial_goals, initial_goal_activator_, make_initial_goal_lineage_,
                               goal_candidates_activator_)
    , resolver_(goal_deactivator_, subgoals_activator_, goal_candidates_deactivator_, chosen_goal_candidates_)
    , binding_horizon_(binding_log_, binding_owners_)
    , base_read_recorder_(binding_horizon_)
    , overlay_bind_map_(globalizer_, base_read_recorder_)
    , explaining_unifier_(globalizer_, &overlay_bind_map_)
    , clash_explainer_(binding_horizon_, overlay_bind_map_, base_read_recorder_, explaining_unifier_,
                       base_read_recorder_)
    , resolution_explainer_(resolution_unifications_, binding_horizon_, overlay_bind_map_, base_read_recorder_,
                            explaining_unifier_, base_read_recorder_)
    , conflict_set_finder_(resolution_nodes_, goal_clashes_, clash_explainer_, resolution_explainer_,
                           binding_owners_, goal_nogood_eliminations_, nogood_store_, turn_records_)
    , failed_alternatives_finder_(turn_records_, path_pool_, nogood_store_)
    , nogood_learner_(turn_records_, nogood_store_, failed_alternatives_finder_, conflict_set_finder_)
    , path_decisions_collector_(path_cursor_, turn_records_)
    , path_resolutions_collector_(path_cursor_)
    , nogood_child_finder_(goal_candidate_rules_, lineage_pool_, path_cursor_, path_pool_, nogood_store_)
    , nogood_filter_(nogood_child_finder_, mhu_, candidate_deactivator_, goal_nogood_eliminations_)
    , pinning_interner_(lineage_pool_, path_pool_)
    , path_advancer_(path_cursor_, path_pool_, pinning_interner_, frontier_budget_, path_cursor_)
    , rule_chooser_(dbuct_.chooser)
    , identical_expr_checker_(shared_bind_map_, globalizer_)
    , pattern_matcher_(shared_bind_map_, identical_expr_checker_)
    , guide_frame_allocator_(k_first_guide_frame_offset)
    , guide_expr_pool_()
    , guide_bind_map_(globalizer_, binding_log_)
    , guide_unifier_(globalizer_, &guide_bind_map_)
    , guide_identical_expr_checker_(guide_bind_map_, globalizer_)
    , function_pattern_matcher_(guide_bind_map_, guide_identical_expr_checker_)
    , pattern_variable_binder_(globalizer_, guide_bind_map_)
    , function_evaluator_(functions, function_pattern_matcher_, guide_frame_allocator_, pattern_variable_binder_,
                          guide_bind_map_, guide_expr_pool_, guide_expr_pool_, guide_unifier_,
                          guide_bind_map_, guide_bind_map_)
    , guide_matcher_(active_goals_, goal_exprs_, pattern_matcher_, guide_frame_allocator_, pattern_variable_binder_,
                     function_evaluator_, guide_bind_map_, guide_frame_allocator_)
    , guided_goal_lister_(active_goals_, guides_in_order, guide_matcher_)
    , guided_goal_shortlist_()
    , guided_turn_goal_chooser_(guided_goal_shortlist_, head_elimination_counts_, shared_degree_finder_)
    , heuristic_turn_goal_chooser_(active_goals_, head_elimination_counts_, shared_degree_finder_)
    , unit_goal_peeker_(unit_goals_, unit_goals_, active_goals_)
    , goal_rng_(random_seed)
    , goal_index_sample_(goal_rng_)
    , goal_fraction_sample_(goal_rng_)
    , random_turn_goal_chooser_(active_goals_, goal_index_sample_)
    , unit_goal_chooser_(unit_goal_peeker_)
    , guided_goal_chooser_(guided_goal_lister_, guided_goal_shortlist_, guided_turn_goal_chooser_)
    , heuristic_goal_chooser_(heuristic_turn_goal_chooser_)
    , random_goal_chooser_(random_turn_goal_chooser_)
    , weighted_goal_chooser_(goal_fraction_sample_, unit_goal_chooser_, guided_goal_chooser_,
                             heuristic_goal_chooser_, random_goal_chooser_,
                             {goal_chooser_weights.unit, goal_chooser_weights.guided,
                              goal_chooser_weights.heuristic, goal_chooser_weights.random})
    , cached_goal_chooser_(path_cursor_, goal_choice_cache_, weighted_goal_chooser_, goal_choice_cache_)
    , turn_taker_(nogood_filter_, conflict_goal_recorder_, statistics_hub_, goal_candidate_rules_,
                  lineage_pool_, rule_chooser_, path_advancer_, decision_counter_, solver_frame_depth_tracker_,
                  decision_counter_, turn_records_)
    , reason_recorder_(unification_finder_, resolution_unifications_, resolution_nodes_)
    , episode_runner_(frontier_budget_, solution_detector_, frontier_budget_, cached_goal_chooser_,
                      get_unit_resolution_, path_advancer_, turn_taker_, path_cursor_, reason_recorder_, mhu_,
                      clash_recording_router_, conflict_goal_recorder_, unit_goal_detector_, unit_goals_, resolver_)
    , reward_(turn_records_, decision_counter_)
    , retractor_(dbuct_.delta, dbuct_.terminator, dbuct_.frame_stack, dbuct_.value_stack_controller,
                 solver_frame_depth_tracker_, statistics_hub_)
    , solver_(initial_goals_activator_, episode_runner_, path_decisions_collector_, conflict_goal_recorder_,
              conflict_set_finder_, nogood_learner_, turn_records_, reward_, reward_, reward_, retractor_)
    , normalizer_(globalizer_, expr_pool_, expr_pool_, shared_bind_map_)
    , driver_(solver_.solve()) {}
