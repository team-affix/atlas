#include "infrastructure/dbuct_pns_curium_manifest.hpp"
#include <utility>

dbuct_pns_curium_manifest::dbuct_pns_curium_manifest(
    db& database,
    initial_goal_exprs& initial_goals,
    uint32_t initial_frame_offset,
    size_t frontier_budget,
    uint32_t random_seed,
    double exploration_constant,
    double grant_k,
    std::unordered_set<uint32_t> tabled_functors)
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
    , expr_pool_()
    , normalizer_(globalizer_, expr_pool_, expr_pool_, shared_bind_map_)
    , expr_var_counter_()
    , tabled_functors_(std::move(tabled_functors))
    , generated_rules_()
    , table_tasks_()
    , table_answers_()
    , known_answers_()
    , goal_table_reads_()
    , pending_table_reads_()
    , nogood_table_reads_()
    , turn_visits_()
    , root_goals_()
    , query_opener_(expr_pool_, expr_pool_, initial_goals, initial_goals, root_goals_, generated_rules_, table_tasks_,
                    table_answers_)
    , query_(query_opener_.open_query(initial_frame_offset))
    , query_rule_lookup_(database, query_)
    , rule_getter_(database, generated_rules_)
    , expr_querier_(database, query_rule_lookup_)
    , querier_(goal_exprs_, expr_querier_)
    , goal_candidate_rules_(ra_rule_id_set_factory_)
    , unit_goals_()
    , candidate_frame_offsets_()
    , chosen_goal_candidates_()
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
    , table_reads_hub_(statistics_hub_, statistics_hub_, goal_table_reads_, goal_table_reads_)
    , rng_(random_seed)
    , dbuct_visits_table_()
    , dbuct_value_table_()
    , mcts_root_tree_node_()
    , dbuct_(dbuct_visits_table_, dbuct_visits_table_,
             dbuct_value_table_, dbuct_value_table_,
             rng_, exploration_constant, grant_k,
             mcts_root_tree_node_.get_mcts_root_node())
    , clash_recording_head_adder_(mhu_, path_cursor_, goal_clashes_)
    , get_resolution_rule_(rule_getter_)
    , conflict_detector_(goal_candidate_rules_)
    , conflict_goal_recorder_(conflict_detector_)
    , tabled_goal_detector_(goal_exprs_, tabled_functors_)
    , rule_unit_goal_detector_(goal_candidate_rules_)
    , unit_goal_detector_(rule_unit_goal_detector_, tabled_goal_detector_, goal_candidate_rules_, rule_getter_)
    , solution_detector_(active_goals_)
    , goal_activator_(goal_exprs_, goal_candidate_rules_, tracking_active_goals_, candidate_frame_offsets_,
                      get_resolution_rule_)
    , goal_deactivator_(goal_exprs_, goal_candidate_rules_, tracking_active_goals_)
    , candidate_deactivator_(candidate_frame_offsets_, goal_candidate_rules_)
    , head_elimination_counting_deactivator_(head_elimination_counts_, candidate_deactivator_)
    , survivor_counting_linker_(goal_candidate_rules_, head_elimination_counts_)
    , candidate_activator_(frame_allocator_, candidate_frame_offsets_, clash_recording_head_adder_,
                           elimination_backlog_, goal_exprs_, rule_getter_, survivor_counting_linker_)
    , candidate_counting_activator_(head_elimination_counts_, candidate_activator_)
    , answer_activator_(frame_allocator_, candidate_frame_offsets_, mhu_, elimination_backlog_, goal_exprs_,
                        rule_getter_, goal_candidate_rules_)
    , elimination_router_(goal_candidate_rules_, active_goals_, elimination_backlog_,
                          head_elimination_counting_deactivator_)
    , unification_finder_(goal_exprs_, rule_getter_, candidate_frame_offsets_)
    , clash_recording_router_(unification_finder_, elimination_router_, path_cursor_, goal_clashes_)
    , get_unit_resolution_(goal_candidate_rules_, lineage_pool_)
    , make_initial_goal_lineage_(lineage_pool_)
    , initial_goal_activator_(root_goals_, make_initial_goal_lineage_, goal_exprs_, goal_candidate_rules_,
                              tracking_active_goals_)
    , goal_candidates_deactivator_(goal_candidate_rules_, lineage_pool_, candidate_deactivator_)
    , goal_candidates_activator_(querier_, lineage_pool_, candidate_counting_activator_, conflict_goal_recorder_,
                                 unit_goal_detector_, unit_goals_)
    , subgoals_activator_(lineage_pool_, goal_activator_, rule_getter_, goal_candidates_activator_)
    , initial_goals_activator_(root_goals_, initial_goal_activator_, make_initial_goal_lineage_,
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
    , clash_getter_(goal_clashes_, goal_table_reads_, pending_table_reads_)
    , blamed_nogood_finder_(nogood_store_, nogood_table_reads_, pending_table_reads_)
    , current_nogood_finder_(nogood_store_, nogood_table_reads_, table_answers_)
    , failed_option_finder_(current_nogood_finder_, nogood_table_reads_, pending_table_reads_)
    , conflict_set_finder_(resolution_nodes_, clash_getter_, clash_explainer_, resolution_explainer_,
                           binding_owners_, goal_nogood_eliminations_, blamed_nogood_finder_, turn_records_)
    , query_completion_detector_(table_tasks_, lineage_pool_, path_pool_, current_nogood_finder_, nogood_table_reads_,
                                 root_goals_)
    , failed_alternatives_finder_(failed_option_finder_, query_completion_detector_, goal_table_reads_, table_answers_,
                                  turn_records_, path_pool_)
    , nogood_inserter_(nogood_store_, pending_table_reads_, nogood_table_reads_)
    , nogood_learner_(turn_records_, nogood_inserter_, failed_alternatives_finder_, conflict_set_finder_)
    , clearing_learner_(nogood_learner_, pending_table_reads_)
    , path_decisions_collector_(path_cursor_, turn_records_)
    , solution_steps_collector_(path_cursor_, turn_records_, goal_nogood_eliminations_, nogood_table_reads_)
    , path_resolutions_collector_(path_cursor_)
    , nogood_child_finder_(goal_candidate_rules_, lineage_pool_, path_cursor_, path_pool_, current_nogood_finder_)
    , nogood_filter_(nogood_child_finder_, mhu_, candidate_deactivator_, goal_nogood_eliminations_)
    , pinning_interner_(lineage_pool_, path_pool_)
    , path_advancer_(path_cursor_, path_pool_, pinning_interner_, frontier_budget_, path_cursor_)
    , rule_chooser_(dbuct_.chooser)
    , goal_chooser_(active_goals_, head_elimination_counts_, shared_degree_finder_)
    , unit_goal_popper_(unit_goals_, active_goals_)
    , unit_first_goal_chooser_(unit_goal_popper_, goal_chooser_)
    , cached_goal_chooser_(path_cursor_, goal_choice_cache_, unit_first_goal_chooser_, goal_choice_cache_)
    , rule_turn_taker_(nogood_filter_, conflict_goal_recorder_, table_reads_hub_, goal_candidate_rules_,
                       lineage_pool_, rule_chooser_, path_advancer_, decision_counter_, solver_frame_depth_tracker_,
                       decision_counter_, turn_records_)
    , goal_call_finder_(goal_exprs_, normalizer_)
    , table_opener_(table_tasks_, expr_var_counter_, expr_pool_, expr_pool_, generated_rules_, table_tasks_,
                    table_answers_, initial_frame_offset)
    , candidates_eliminator_(goal_candidate_rules_, lineage_pool_, mhu_, candidate_deactivator_)
    , goal_caller_(goal_call_finder_, table_opener_, table_answers_, goal_table_reads_, expr_var_counter_,
                   frame_allocator_, goal_exprs_, path_cursor_, goal_clashes_, candidates_eliminator_)
    , answer_options_finder_(goal_table_reads_, table_answers_, lineage_pool_, lineage_pool_, path_cursor_, path_pool_,
                             current_nogood_finder_, goal_nogood_eliminations_)
    , answer_chooser_(path_cursor_, turn_visits_, turn_visits_, rule_chooser_)
    , answer_turn_taker_(table_reads_hub_, goal_caller_, answer_options_finder_, conflict_goal_recorder_,
                         answer_chooser_, answer_activator_, path_advancer_, lineage_pool_, decision_counter_,
                         solver_frame_depth_tracker_, decision_counter_, turn_records_)
    , turn_taker_(tabled_goal_detector_, answer_turn_taker_, rule_turn_taker_)
    , reason_recorder_(unification_finder_, resolution_unifications_, resolution_nodes_)
    , episode_runner_(frontier_budget_, solution_detector_, frontier_budget_, cached_goal_chooser_,
                      get_unit_resolution_, path_advancer_, turn_taker_, path_cursor_, reason_recorder_, mhu_,
                      clash_recording_router_, conflict_goal_recorder_, unit_goal_detector_, unit_goals_, resolver_)
    , task_finder_(path_cursor_)
    , query_solution_detector_(task_finder_, query_)
    , answer_recorder_(task_finder_, table_tasks_, resolution_unifications_, normalizer_, known_answers_,
                       known_answers_, generated_rules_, table_answers_)
    , answer_recording_runner_(episode_runner_, query_solution_detector_, answer_recorder_)
    , reward_(turn_records_, decision_counter_)
    , table_growth_reward_(query_solution_detector_, reward_, task_finder_, table_tasks_, table_answers_)
    , retractor_(dbuct_.delta, dbuct_.terminator, dbuct_.frame_stack, dbuct_.value_stack_controller,
                 solver_frame_depth_tracker_, table_reads_hub_)
    , solver_(initial_goals_activator_, answer_recording_runner_, solution_steps_collector_, conflict_goal_recorder_,
              conflict_set_finder_, clearing_learner_, turn_records_, table_growth_reward_, reward_, reward_,
              retractor_)
    , driver_(solver_.solve()) {}
