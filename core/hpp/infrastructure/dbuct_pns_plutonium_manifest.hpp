#ifndef DBUCT_PNS_PLUTONIUM_MANIFEST_HPP
#define DBUCT_PNS_PLUTONIUM_MANIFEST_HPP

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "infrastructure/injected_tree_dbuct_manifest.hpp"
#include "infrastructure/paged_mcts_tree.hpp"
#include "infrastructure/pns_chunk_clock.hpp"
#include "infrastructure/pns_mapped_region.hpp"
#include "infrastructure/pns_paged_path_store.hpp"
#include "infrastructure/pns_record_slab.hpp"
#include "infrastructure/pns_residency_retractor.hpp"
#include "infrastructure/pns_residency_trimmer.hpp"
#include "infrastructure/pns_resident_memory_meter.hpp"

#include "infrastructure/candidate_activator.hpp"
#include "infrastructure/candidate_deactivator.hpp"
#include "infrastructure/conflict_detector.hpp"
#include "infrastructure/db.hpp"
#include "infrastructure/elimination_router.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/expr_querier.hpp"
#include "infrastructure/get_resolution_rule.hpp"
#include "infrastructure/get_unit_resolution.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/goal_activator.hpp"
#include "infrastructure/goal_candidates_activator.hpp"
#include "infrastructure/goal_candidates_deactivator.hpp"
#include "infrastructure/goal_deactivator.hpp"
#include "infrastructure/initial_goal_activator.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/initial_goals_activator.hpp"
#include "infrastructure/make_initial_goal_lineage.hpp"
#include "infrastructure/normalizer.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/querier.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/resolver.hpp"
#include "infrastructure/solution_detector.hpp"
#include "infrastructure/solver_driver.hpp"
#include "infrastructure/solver_frame_depth_tracker.hpp"
#include "infrastructure/subgoals_activator.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "infrastructure/unit_goal_detector.hpp"

#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/dbuct_candidate_frame_offsets.hpp"
#include "infrastructure/dbuct_chosen_goal_candidates.hpp"
#include "infrastructure/dbuct_elimination_backlog.hpp"
#include "infrastructure/dbuct_frame_bump_allocator.hpp"
#include "infrastructure/dbuct_goal_candidate_rules.hpp"
#include "infrastructure/dbuct_goal_exprs.hpp"
#include "infrastructure/dbuct_mhu_elimination_generator.hpp"
#include "infrastructure/dbuct_unit_goals.hpp"

#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_active_unit_goal_popper.hpp"
#include "infrastructure/pns_base_read_recorder.hpp"
#include "infrastructure/pns_binding_horizon.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_cached_goal_chooser.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_candidate_counting_activator.hpp"
#include "infrastructure/pns_clash_explainer.hpp"
#include "infrastructure/pns_clash_recording_head_adder.hpp"
#include "infrastructure/pns_clash_recording_router.hpp"
#include "infrastructure/pns_conflict_goal_recorder.hpp"
#include "infrastructure/pns_conflict_set_finder.hpp"
#include "infrastructure/pns_constrained_goal_chooser.hpp"
#include "infrastructure/pns_decision_counter.hpp"
#include "infrastructure/pns_episode_runner.hpp"
#include "infrastructure/pns_failed_alternatives_finder.hpp"
#include "infrastructure/pns_frame_hub.hpp"
#include "infrastructure/pns_frontier_budget.hpp"
#include "infrastructure/pns_goal_clashes.hpp"
#include "infrastructure/pns_goal_nogood_eliminations.hpp"
#include "infrastructure/pns_goal_statistics_frame_hub.hpp"
#include "infrastructure/pns_head_elimination_counting_deactivator.hpp"
#include "infrastructure/pns_head_elimination_counts.hpp"
#include "infrastructure/pns_lineage_pinning_path_interner.hpp"
#include "infrastructure/pns_lineage_pool.hpp"
#include "infrastructure/pns_nogood_child_finder.hpp"
#include "infrastructure/pns_nogood_filter.hpp"
#include "infrastructure/pns_nogood_learner.hpp"
#include "infrastructure/pns_erasable_nogood_store.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "infrastructure/pns_owner_recording_binder.hpp"
#include "infrastructure/pns_path_advancer.hpp"
#include "infrastructure/pns_path_cursor.hpp"
#include "infrastructure/pns_path_decisions_collector.hpp"
#include "infrastructure/pns_path_resolutions_collector.hpp"
#include "infrastructure/pns_representative_collector.hpp"
#include "infrastructure/pns_representative_tracking_active_goals.hpp"
#include "infrastructure/pns_representative_tracking_binder.hpp"
#include "infrastructure/pns_resolution_explainer.hpp"
#include "infrastructure/pns_resolution_nodes.hpp"
#include "infrastructure/pns_resolution_reason_recorder.hpp"
#include "infrastructure/pns_resolution_unification_finder.hpp"
#include "infrastructure/pns_resolution_unifications.hpp"
#include "infrastructure/pns_shared_binder.hpp"
#include "infrastructure/pns_shared_degree_finder.hpp"
#include "infrastructure/pns_shared_representatives.hpp"
#include "infrastructure/pns_solver.hpp"
#include "infrastructure/pns_survivor_counting_linker.hpp"
#include "infrastructure/pns_turn_records.hpp"
#include "infrastructure/pns_trimming_retractor.hpp"
#include "infrastructure/pns_turn_taker.hpp"
#include "infrastructure/pns_unit_first_goal_chooser.hpp"
#include "infrastructure/pns_untrimmed_nogood_recorder.hpp"
#include "infrastructure/pns_untrimmed_nogoods.hpp"

#include "infrastructure/dbuct_pns_gallium_reward.hpp"
#include "infrastructure/dbuct_pns_nogood_trim_counter.hpp"
#include "infrastructure/dbuct_pns_nogood_trimmer.hpp"
#include "infrastructure/dbuct_pns_path_erase_counter.hpp"
#include "infrastructure/dbuct_pns_path_trimmer.hpp"
#include "infrastructure/dbuct_pns_retractor.hpp"
#include "infrastructure/dbuct_pns_rule_chooser.hpp"
#include "infrastructure/dbuct_pns_tree_node_erase_counter.hpp"
#include "infrastructure/dbuct_pns_tree_trimmer.hpp"
#include "infrastructure/dbuct_pns_trim_tally.hpp"
#include "infrastructure/dbuct_pns_turn_tree_node_recorder.hpp"

// Composition root of Plutonium: Uranium (Gallium's search, trimmed below each learned nogood) with its path nodes and
// DBUCT tree kept in a file-backed region instead of hash tables. Path nodes, with the goal chosen at each and the tree
// node each turn reached, are records of pns_paged_path_store; tree nodes, with their visits and values, are records
// of paged_mcts_tree. Both take their records from one pns_mapped_region in 1 MB chunks and touch a record's chunk on
// every access. After each episode the process's resident memory is measured, and while it is over the budget the
// least recently touched chunks are paged out to the file (pns_residency_trimmer). Nogoods, lineages and per-episode
// state stay in ordinary memory.
struct dbuct_pns_plutonium_manifest {
    using shared_bind_map_t          = dbuct_bind_map<globalizer>;
    using binding_log_t              = pns_binding_log<globalizer>;
    using shared_binder_t            = pns_shared_binder<binding_log_t, shared_bind_map_t>;
    using local_bind_map_t           = dbuct_bind_map<globalizer>;
    using local_bind_map_factory_t   = dbuct_bind_map_factory<globalizer>;
    using local_bind_map_pool_t      = pool_allocator<local_bind_map_t>;
    using local_unifier_t            = unifier<globalizer, local_bind_map_t>;
    using unifier_factory_t          = unifier_factory<globalizer, local_bind_map_t>;
    using goal_exprs_t               = dbuct_goal_exprs;
    using goal_candidate_rules_t     = dbuct_goal_candidate_rules;
    using unit_goals_t               = dbuct_unit_goals;
    using candidate_frame_offsets_t  = dbuct_candidate_frame_offsets;
    using chosen_goal_candidates_t   = dbuct_chosen_goal_candidates;
    using frame_bump_allocator_t     = dbuct_frame_bump_allocator;
    using elimination_backlog_t      = dbuct_elimination_backlog;

    using chunk_clock_t                    = pns_chunk_clock<pns_mapped_region>;
    using slab_t                     = pns_record_slab<pns_mapped_region>;
    using path_store_t               = pns_paged_path_store<slab_t, slab_t, chunk_clock_t>;
    using tree_t                     = paged_mcts_tree<slab_t, chunk_clock_t>;
    using dbuct_visits_table_t       = tree_t;
    using dbuct_t                    = injected_tree_dbuct_manifest<tree_t, tree_t, tree_t, tree_t, tree_t>;

    using representative_collector_t = pns_representative_collector<shared_bind_map_t, globalizer>;
    using shared_representatives_t   = pns_shared_representatives<goal_exprs_t, representative_collector_t>;
    using shared_degree_finder_t     = pns_shared_degree_finder<shared_representatives_t, shared_representatives_t>;
    using tracking_active_goals_t    = pns_representative_tracking_active_goals<pns_active_goals,
                                                                                shared_representatives_t,
                                                                                shared_representatives_t,
                                                                                pns_active_goals>;
    using owner_recording_binder_t   = pns_owner_recording_binder<pns_path_cursor, pns_binding_owners,
                                                                  shared_binder_t>;
    using tracking_binder_t          = pns_representative_tracking_binder<owner_recording_binder_t,
                                                                          shared_representatives_t>;
    using mhu_t                      = dbuct_mhu_elimination_generator<
                                           local_bind_map_t, tracking_binder_t, shared_bind_map_t,
                                           local_bind_map_pool_t, local_bind_map_pool_t, local_bind_map_pool_t,
                                           local_bind_map_factory_t, local_unifier_t, unifier_factory_t,
                                           pns_lineage_pool, expr_pool, globalizer, goal_candidate_rules_t>;
    using clash_recording_head_adder_t = pns_clash_recording_head_adder<mhu_t, pns_path_cursor, pns_goal_clashes>;

    using get_resolution_rule_t         = get_resolution_rule<db>;
    using conflict_detector_t           = conflict_detector<goal_candidate_rules_t>;
    using conflict_goal_recorder_t      = pns_conflict_goal_recorder<conflict_detector_t>;
    using unit_goal_detector_t          = unit_goal_detector<goal_candidate_rules_t>;
    using solution_detector_t           = solution_detector<pns_active_goals>;
    using goal_activator_t              = goal_activator<goal_exprs_t, goal_candidate_rules_t, tracking_active_goals_t,
                                                         candidate_frame_offsets_t, get_resolution_rule_t>;
    using goal_deactivator_t            = goal_deactivator<goal_exprs_t, goal_candidate_rules_t,
                                                           tracking_active_goals_t>;
    using candidate_deactivator_t       = candidate_deactivator<candidate_frame_offsets_t, goal_candidate_rules_t>;
    using head_elimination_counting_deactivator_t = pns_head_elimination_counting_deactivator<
                                                        pns_head_elimination_counts, candidate_deactivator_t>;
    using survivor_counting_linker_t    = pns_survivor_counting_linker<goal_candidate_rules_t,
                                                                       pns_head_elimination_counts>;
    using candidate_activator_t         = candidate_activator<frame_bump_allocator_t, candidate_frame_offsets_t,
                                                              clash_recording_head_adder_t, elimination_backlog_t,
                                                              goal_exprs_t, db, survivor_counting_linker_t>;
    using candidate_counting_activator_t = pns_candidate_counting_activator<pns_head_elimination_counts,
                                                                            candidate_activator_t>;
    using elimination_router_t          = elimination_router<goal_candidate_rules_t, pns_active_goals,
                                                             elimination_backlog_t,
                                                             head_elimination_counting_deactivator_t>;
    using unification_finder_t          = pns_resolution_unification_finder<goal_exprs_t, db,
                                                                            candidate_frame_offsets_t>;
    using clash_recording_router_t      = pns_clash_recording_router<unification_finder_t, elimination_router_t,
                                                                     pns_path_cursor, pns_goal_clashes>;
    using get_unit_resolution_t         = get_unit_resolution<goal_candidate_rules_t, pns_lineage_pool>;
    using make_initial_goal_lineage_t   = make_initial_goal_lineage<pns_lineage_pool>;
    using initial_goal_activator_t      = initial_goal_activator<initial_goal_exprs, make_initial_goal_lineage_t,
                                                                 goal_exprs_t, goal_candidate_rules_t,
                                                                 tracking_active_goals_t>;
    using goal_candidates_deactivator_t = goal_candidates_deactivator<goal_candidate_rules_t, pns_lineage_pool,
                                                                      candidate_deactivator_t>;
    using expr_querier_t                = expr_querier<db, db>;
    using querier_t                     = querier<goal_exprs_t, expr_querier_t>;
    using goal_candidates_activator_t   = goal_candidates_activator<querier_t, pns_lineage_pool,
                                                                    candidate_counting_activator_t,
                                                                    conflict_goal_recorder_t, unit_goal_detector_t,
                                                                    unit_goals_t>;
    using subgoals_activator_t          = subgoals_activator<pns_lineage_pool, goal_activator_t, db,
                                                             goal_candidates_activator_t>;
    using initial_goals_activator_t     = initial_goals_activator<initial_goal_exprs, initial_goal_activator_t,
                                                                  make_initial_goal_lineage_t,
                                                                  goal_candidates_activator_t>;
    using resolver_t                    = resolver<goal_deactivator_t, subgoals_activator_t,
                                                   goal_candidates_deactivator_t, chosen_goal_candidates_t>;

    using binding_horizon_t             = pns_binding_horizon<binding_log_t, pns_binding_owners>;
    using base_read_recorder_t          = pns_base_read_recorder<binding_horizon_t>;
    using overlay_bind_map_t            = pns_overlay_bind_map<globalizer, base_read_recorder_t>;
    using explaining_unifier_t          = unifier<globalizer, overlay_bind_map_t>;
    using clash_explainer_t             = pns_clash_explainer<binding_horizon_t, overlay_bind_map_t,
                                                              base_read_recorder_t, explaining_unifier_t,
                                                              base_read_recorder_t>;
    using resolution_explainer_t        = pns_resolution_explainer<pns_resolution_unifications, binding_horizon_t,
                                                                   overlay_bind_map_t, base_read_recorder_t,
                                                                   explaining_unifier_t, base_read_recorder_t>;
    using conflict_set_finder_t         = pns_conflict_set_finder<pns_resolution_nodes, pns_goal_clashes,
                                                                  clash_explainer_t, resolution_explainer_t,
                                                                  pns_binding_owners, pns_goal_nogood_eliminations,
                                                                  pns_erasable_nogood_store, pns_turn_records>;
    using failed_alternatives_finder_t  = pns_failed_alternatives_finder<pns_turn_records, path_store_t,
                                                                         pns_erasable_nogood_store>;
    using untrimmed_recorder_t          = pns_untrimmed_nogood_recorder<pns_erasable_nogood_store,
                                                                        pns_untrimmed_nogoods>;
    using nogood_learner_t              = pns_nogood_learner<pns_turn_records, untrimmed_recorder_t,
                                                             failed_alternatives_finder_t, conflict_set_finder_t>;
    using path_decisions_collector_t    = pns_path_decisions_collector<pns_path_cursor, pns_turn_records>;
    using path_resolutions_collector_t  = pns_path_resolutions_collector<pns_path_cursor>;

    using hub_t = pns_frame_hub<
        pns_lineage_pool, pns_lineage_pool,
        solver_frame_depth_tracker, solver_frame_depth_tracker,
        goal_exprs_t, goal_exprs_t,
        goal_candidate_rules_t, goal_candidate_rules_t,
        chosen_goal_candidates_t, chosen_goal_candidates_t,
        unit_goals_t, unit_goals_t,
        candidate_frame_offsets_t, candidate_frame_offsets_t,
        frame_bump_allocator_t, frame_bump_allocator_t,
        elimination_backlog_t, elimination_backlog_t,
        pns_active_goals, pns_active_goals,
        shared_bind_map_t, shared_bind_map_t,
        binding_log_t, binding_log_t,
        mhu_t, mhu_t,
        pns_binding_owners, pns_binding_owners,
        pns_resolution_nodes, pns_resolution_nodes,
        pns_resolution_unifications, pns_resolution_unifications,
        pns_goal_clashes, pns_goal_clashes,
        pns_goal_nogood_eliminations, pns_goal_nogood_eliminations,
        pns_turn_records, pns_turn_records,
        pns_decision_counter, pns_decision_counter,
        pns_path_cursor, pns_path_cursor>;
    using statistics_hub_t  = pns_goal_statistics_frame_hub<hub_t, hub_t,
                                                            pns_head_elimination_counts, pns_head_elimination_counts,
                                                            shared_representatives_t, shared_representatives_t>;
    using goal_chooser_t    = pns_constrained_goal_chooser<pns_active_goals, pns_head_elimination_counts,
                                                           shared_degree_finder_t>;
    using nogood_child_finder_t = pns_nogood_child_finder<goal_candidate_rules_t, pns_lineage_pool, pns_path_cursor,
                                                          path_store_t, pns_erasable_nogood_store>;
    using nogood_filter_t   = pns_nogood_filter<nogood_child_finder_t, mhu_t, candidate_deactivator_t,
                                                pns_goal_nogood_eliminations>;
    using pinning_interner_t = pns_lineage_pinning_path_interner<pns_lineage_pool, path_store_t>;
    using path_advancer_t   = pns_path_advancer<pns_path_cursor, path_store_t, pinning_interner_t,
                                                pns_frontier_budget, pns_path_cursor>;
    using rule_chooser_t    = dbuct_pns_rule_chooser<typename dbuct_t::chooser_t>;
    using unit_goal_popper_t = pns_active_unit_goal_popper<unit_goals_t, pns_active_goals>;
    using unit_first_goal_chooser_t = pns_unit_first_goal_chooser<unit_goal_popper_t, goal_chooser_t>;
    using cached_goal_chooser_t = pns_cached_goal_chooser<pns_path_cursor, path_store_t,
                                                          unit_first_goal_chooser_t, path_store_t>;
    using turn_tree_node_recorder_t = dbuct_pns_turn_tree_node_recorder<pns_turn_records,
                                                                        typename dbuct_t::walk_recorder_t,
                                                                        path_store_t>;
    using turn_taker_t      = pns_turn_taker<nogood_filter_t, conflict_goal_recorder_t, statistics_hub_t,
                                             goal_candidate_rules_t, pns_lineage_pool, rule_chooser_t, path_advancer_t,
                                             pns_decision_counter, solver_frame_depth_tracker, pns_decision_counter,
                                             turn_tree_node_recorder_t>;
    using reason_recorder_t = pns_resolution_reason_recorder<unification_finder_t, pns_resolution_unifications,
                                                             pns_resolution_nodes>;
    using episode_runner_t  = pns_episode_runner<pns_frontier_budget, solution_detector_t, pns_frontier_budget,
                                                 cached_goal_chooser_t, get_unit_resolution_t, path_advancer_t,
                                                 turn_taker_t,
                                                 pns_path_cursor, reason_recorder_t, mhu_t,
                                                 clash_recording_router_t, conflict_goal_recorder_t,
                                                 unit_goal_detector_t, unit_goals_t, resolver_t>;
    using reward_t          = dbuct_pns_gallium_reward<pns_turn_records, pns_decision_counter>;
    using retractor_t       = dbuct_pns_retractor<typename dbuct_t::delta_t, typename dbuct_t::terminator_t,
                                                  typename dbuct_t::frame_stack_t,
                                                  typename dbuct_t::value_stack_controller_t,
                                                  solver_frame_depth_tracker, statistics_hub_t>;
    using path_erase_counter_t = dbuct_pns_path_erase_counter<path_store_t, dbuct_pns_trim_tally>;
    using tree_node_erase_counter_t = dbuct_pns_tree_node_erase_counter<dbuct_visits_table_t, dbuct_pns_trim_tally>;
    using path_trimmer_t    = dbuct_pns_path_trimmer<path_store_t, path_store_t,
                                                     path_store_t, pns_erasable_nogood_store,
                                                     path_store_t, path_erase_counter_t,
                                                     path_store_t>;
    using tree_trimmer_t    = dbuct_pns_tree_trimmer<path_store_t, tree_t, tree_node_erase_counter_t, tree_t,
                                                     tree_t>;
    using nogood_trimmer_t  = dbuct_pns_nogood_trimmer<path_trimmer_t, tree_trimmer_t>;
    using nogood_trim_counter_t = dbuct_pns_nogood_trim_counter<nogood_trimmer_t, dbuct_pns_trim_tally>;
    using trimming_retractor_t = pns_trimming_retractor<retractor_t, pns_untrimmed_nogoods, nogood_trim_counter_t>;
    using residency_trimmer_t = pns_residency_trimmer<pns_resident_memory_meter, chunk_clock_t, pns_mapped_region>;
    using residency_retractor_t = pns_residency_retractor<trimming_retractor_t, residency_trimmer_t, chunk_clock_t>;
    using solver_t          = pns_solver<initial_goals_activator_t, episode_runner_t, path_decisions_collector_t,
                                         conflict_goal_recorder_t, conflict_set_finder_t, nogood_learner_t,
                                         pns_turn_records, reward_t, reward_t, reward_t, residency_retractor_t>;

    static constexpr size_t k_reserved_bytes = size_t(1) << 40;
    static constexpr size_t k_chunk_bytes = size_t(1) << 20;
    using normalizer_t      = normalizer<globalizer, expr_pool, expr_pool, shared_bind_map_t>;

    dbuct_pns_plutonium_manifest(
        db& database,
        initial_goal_exprs& initial_goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        size_t memory_budget_bytes,
        const std::string& cache_directory);

    pns_mapped_region              region_;
    pns_resident_memory_meter      resident_memory_meter_;
    chunk_clock_t                        clock_;
    slab_t                         path_slab_;
    slab_t                         tree_slab_;
    path_store_t                   path_store_;
    tree_t                         tree_;
    globalizer                     globalizer_;
    shared_bind_map_t              shared_bind_map_;
    binding_log_t                  binding_log_;
    shared_binder_t                shared_binder_;
    local_bind_map_factory_t       local_bind_map_factory_;
    local_bind_map_pool_t          local_bind_map_pool_;
    unifier_factory_t              unifier_factory_;
    pns_lineage_pool               lineage_pool_;
    ra_rule_id_set_factory         ra_rule_id_set_factory_;
    pns_active_goals               active_goals_;
    goal_exprs_t                   goal_exprs_;
    expr_querier_t                 expr_querier_;
    querier_t                      querier_;
    goal_candidate_rules_t         goal_candidate_rules_;
    unit_goals_t                   unit_goals_;
    candidate_frame_offsets_t      candidate_frame_offsets_;
    chosen_goal_candidates_t       chosen_goal_candidates_;
    expr_pool                      expr_pool_;
    frame_bump_allocator_t         frame_allocator_;
    elimination_backlog_t          elimination_backlog_;
    solver_frame_depth_tracker     solver_frame_depth_tracker_;
    pns_erasable_nogood_store      nogood_store_;
    pns_untrimmed_nogoods          untrimmed_nogoods_;
    dbuct_pns_trim_tally           trim_tally_;
    pns_frontier_budget            frontier_budget_;
    pns_path_cursor                path_cursor_;
    pns_decision_counter           decision_counter_;
    pns_binding_owners             binding_owners_;
    pns_resolution_nodes           resolution_nodes_;
    pns_resolution_unifications    resolution_unifications_;
    pns_goal_clashes               goal_clashes_;
    pns_goal_nogood_eliminations   goal_nogood_eliminations_;
    pns_turn_records               turn_records_;
    pns_head_elimination_counts    head_elimination_counts_;
    representative_collector_t     representative_collector_;
    shared_representatives_t       shared_representatives_;
    shared_degree_finder_t         shared_degree_finder_;
    tracking_active_goals_t        tracking_active_goals_;
    owner_recording_binder_t       owner_recording_binder_;
    tracking_binder_t              tracking_binder_;
    mhu_t                          mhu_;
    hub_t                          hub_;
    statistics_hub_t               statistics_hub_;
    std::mt19937                   rng_;
    dbuct_t                        dbuct_;
    clash_recording_head_adder_t   clash_recording_head_adder_;
    get_resolution_rule_t          get_resolution_rule_;
    conflict_detector_t            conflict_detector_;
    conflict_goal_recorder_t       conflict_goal_recorder_;
    unit_goal_detector_t           unit_goal_detector_;
    solution_detector_t            solution_detector_;
    goal_activator_t               goal_activator_;
    goal_deactivator_t             goal_deactivator_;
    candidate_deactivator_t        candidate_deactivator_;
    head_elimination_counting_deactivator_t head_elimination_counting_deactivator_;
    survivor_counting_linker_t     survivor_counting_linker_;
    candidate_activator_t          candidate_activator_;
    candidate_counting_activator_t candidate_counting_activator_;
    elimination_router_t           elimination_router_;
    unification_finder_t           unification_finder_;
    clash_recording_router_t       clash_recording_router_;
    get_unit_resolution_t          get_unit_resolution_;
    make_initial_goal_lineage_t    make_initial_goal_lineage_;
    initial_goal_activator_t       initial_goal_activator_;
    goal_candidates_deactivator_t  goal_candidates_deactivator_;
    goal_candidates_activator_t    goal_candidates_activator_;
    subgoals_activator_t           subgoals_activator_;
    initial_goals_activator_t      initial_goals_activator_;
    resolver_t                     resolver_;
    binding_horizon_t              binding_horizon_;
    base_read_recorder_t           base_read_recorder_;
    overlay_bind_map_t             overlay_bind_map_;
    explaining_unifier_t           explaining_unifier_;
    clash_explainer_t              clash_explainer_;
    resolution_explainer_t         resolution_explainer_;
    conflict_set_finder_t          conflict_set_finder_;
    failed_alternatives_finder_t   failed_alternatives_finder_;
    untrimmed_recorder_t           untrimmed_recorder_;
    nogood_learner_t               nogood_learner_;
    path_decisions_collector_t     path_decisions_collector_;
    path_resolutions_collector_t   path_resolutions_collector_;
    nogood_child_finder_t          nogood_child_finder_;
    nogood_filter_t                nogood_filter_;
    pinning_interner_t             pinning_interner_;
    path_advancer_t                path_advancer_;
    rule_chooser_t                 rule_chooser_;
    goal_chooser_t                 goal_chooser_;
    unit_goal_popper_t             unit_goal_popper_;
    unit_first_goal_chooser_t      unit_first_goal_chooser_;
    cached_goal_chooser_t          cached_goal_chooser_;
    turn_tree_node_recorder_t      turn_tree_node_recorder_;
    turn_taker_t                   turn_taker_;
    reason_recorder_t              reason_recorder_;
    episode_runner_t               episode_runner_;
    reward_t                       reward_;
    retractor_t                    retractor_;
    path_erase_counter_t           path_erase_counter_;
    tree_node_erase_counter_t      tree_node_erase_counter_;
    path_trimmer_t                 path_trimmer_;
    tree_trimmer_t                 tree_trimmer_;
    nogood_trimmer_t               nogood_trimmer_;
    nogood_trim_counter_t          nogood_trim_counter_;
    trimming_retractor_t           trimming_retractor_;
    residency_trimmer_t            residency_trimmer_;
    residency_retractor_t          residency_retractor_;
    solver_t                       solver_;
    normalizer_t                   normalizer_;
    solver_driver                  driver_;
};

#endif
