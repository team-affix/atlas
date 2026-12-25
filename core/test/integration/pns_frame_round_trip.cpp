// Integration: one turn frame of Gallium, pushed and popped through pns_goal_statistics_frame_hub over pns_frame_hub,
// across every real store a turn frame covers, the real MHU and both goal-statistics trackers included.
//
// The contract checked here: a single push and pop returns every store to its state before the push, together, and
// nested frames unwind one at a time. The per-store unit tests check each store alone; this checks that the two hubs
// reach all of them.

#include <cstdint>
#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/coroutine.hpp"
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
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_decision_counter.hpp"
#include "infrastructure/pns_frame_hub.hpp"
#include "infrastructure/pns_goal_clashes.hpp"
#include "infrastructure/pns_goal_nogood_eliminations.hpp"
#include "infrastructure/pns_goal_statistics_frame_hub.hpp"
#include "infrastructure/pns_head_elimination_counts.hpp"
#include "infrastructure/pns_lineage_pool.hpp"
#include "infrastructure/pns_path_cursor.hpp"
#include "infrastructure/pns_representative_collector.hpp"
#include "infrastructure/pns_resolution_nodes.hpp"
#include "infrastructure/pns_resolution_unifications.hpp"
#include "infrastructure/pns_shared_binder.hpp"
#include "infrastructure/pns_shared_representatives.hpp"
#include "infrastructure/pns_turn_records.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/solver_frame_depth_tracker.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

namespace {

using shared_bind_map_t = dbuct_bind_map<globalizer>;
using binding_log_t = pns_binding_log<globalizer>;
using shared_binder_t = pns_shared_binder<binding_log_t, shared_bind_map_t>;
using local_bind_map_t = dbuct_bind_map<globalizer>;
using local_pool_t = pool_allocator<local_bind_map_t>;
using mhu_t = dbuct_mhu_elimination_generator<
    local_bind_map_t, shared_bind_map_t, shared_bind_map_t, local_pool_t, local_pool_t, local_pool_t,
    dbuct_bind_map_factory<globalizer>, unifier<globalizer, local_bind_map_t>,
    unifier_factory<globalizer, local_bind_map_t>, pns_lineage_pool, expr_pool, globalizer, dbuct_goal_candidate_rules>;
using collector_t = pns_representative_collector<shared_bind_map_t, globalizer>;
using index_t = pns_shared_representatives<dbuct_goal_exprs, collector_t>;
using hub_t = pns_frame_hub<
    pns_lineage_pool, pns_lineage_pool,
    solver_frame_depth_tracker, solver_frame_depth_tracker,
    dbuct_goal_exprs, dbuct_goal_exprs,
    dbuct_goal_candidate_rules, dbuct_goal_candidate_rules,
    dbuct_chosen_goal_candidates, dbuct_chosen_goal_candidates,
    dbuct_unit_goals, dbuct_unit_goals,
    dbuct_candidate_frame_offsets, dbuct_candidate_frame_offsets,
    dbuct_frame_bump_allocator, dbuct_frame_bump_allocator,
    dbuct_elimination_backlog, dbuct_elimination_backlog,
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
using statistics_hub_t = pns_goal_statistics_frame_hub<hub_t, hub_t, pns_head_elimination_counts,
                                                       pns_head_elimination_counts, index_t, index_t>;

struct PnsFrameRoundTripIntegrationTest : public ::testing::Test {
    test_functors functors;
    expr_pool pool;
    globalizer globals;
    shared_bind_map_t shared{globals};
    binding_log_t binding_log{globals};
    shared_binder_t shared_binder{binding_log, shared};
    dbuct_bind_map_factory<globalizer> local_factory{globals};
    local_pool_t local_pool;
    unifier_factory<globalizer, local_bind_map_t> unifiers{globals};
    pns_lineage_pool lineages;
    ra_rule_id_set_factory rule_sets;
    solver_frame_depth_tracker depth;
    dbuct_goal_exprs goal_exprs;
    dbuct_goal_candidate_rules candidates{rule_sets};
    dbuct_chosen_goal_candidates chosen;
    dbuct_unit_goals units;
    dbuct_candidate_frame_offsets offsets;
    dbuct_frame_bump_allocator allocator{1};
    dbuct_elimination_backlog backlog;
    pns_active_goals active_goals;
    mhu_t mhu{shared, shared, lineages, pool, globals, local_pool, local_pool, local_pool, local_factory, unifiers,
              candidates};
    pns_binding_owners owners;
    pns_resolution_nodes nodes;
    pns_resolution_unifications unifications;
    pns_goal_clashes clashes;
    pns_goal_nogood_eliminations nogood_eliminations;
    pns_turn_records turns;
    pns_decision_counter decisions;
    pns_path_cursor cursor;
    pns_head_elimination_counts counts;
    collector_t collector{shared, globals};
    index_t index{goal_exprs, collector};
    hub_t hub{lineages, lineages, depth, depth, goal_exprs, goal_exprs, candidates, candidates, chosen, chosen, units,
              units, offsets, offsets, allocator, allocator, backlog, backlog, active_goals, active_goals, shared,
              shared, binding_log, binding_log, mhu, mhu, owners, owners, nodes, nodes, unifications, unifications,
              clashes, clashes, nogood_eliminations, nogood_eliminations, turns, turns, decisions, decisions, cursor,
              cursor};
    statistics_hub_t statistics_hub{hub, hub, counts, counts, index, index};

    // State before the frame: goal p(X) is active with one linked candidate p(a), whose head is in MHU, and which
    // is counted as a candidate that survived. The cursor is at before_node.
    const expr* goal_expr = pool.make_functor(functors.id("p"), {pool.make_var(0)});
    const expr* head_expr = pool.make_functor(functors.id("p"), {pool.make_functor(functors.id("a"), {})});
    const goal_lineage* goal = lineages.make_goal_lineage(nullptr, 0);
    const goal_lineage* inner_goal = lineages.make_goal_lineage(nullptr, 1);
    const resolution_lineage* candidate = lineages.make_resolution_lineage(goal, rule_id{0});
    pns_path before_node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path inside_node{.parent = &before_node, .resolution = candidate, .depth = 2};
    size_t base_depth = depth.solver_frame_depth();
    uint32_t base_allocator_offset = allocator.peek();

    PnsFrameRoundTripIntegrationTest() {
        goal_exprs.set(goal, framed_expr{goal_expr, 0});
        candidates.insert(goal);
        active_goals.insert_active_goal(goal);
        index.track_goal(goal);
        counts.count_candidate(goal);
        EXPECT_TRUE(mhu.try_add_head(candidate, framed_expr{goal_expr, 0}, framed_expr{head_expr, 1}));
        offsets.set(candidate, 1);
        candidates.link_goal_candidate(goal, rule_id{0});
        counts.count_survivor(goal);
        cursor.move_to(&before_node);
    }

    // Changes every store, as one turn does.
    void change_every_store() {
        const uint32_t x_key = globals.globalize(0, 0);
        lineages.make_resolution_lineage(goal, rule_id{1});
        mhu.remove_head(candidate);
        offsets.unset(candidate);
        candidates.unlink_goal_candidate(goal, rule_id{0});
        counts.count_head_elimination(goal);
        chosen.set(goal, rule_id{0});
        units.push(goal);
        (void)allocator.bump(5);
        backlog.insert_backlogged_elimination(candidate);
        shared_binder.bind(x_key, framed_expr{pool.make_functor(functors.id("a"), {}), 0});
        index.track_binding(x_key, framed_expr{pool.make_functor(functors.id("a"), {}), 0});
        owners.record_owner(x_key, &inside_node);
        nodes.record_node(candidate, &inside_node);
        unifications.record_unification(&inside_node, pns_resolution_unification{.goal = {goal_expr, 0},
                                                                                  .head = {head_expr, 1}});
        clashes.add_clash(goal, pns_clash{.unification = {.goal = {goal_expr, 0}, .head = {head_expr, 1}},
                                          .node = &inside_node});
        nogood_eliminations.add_nogood_elimination(goal, &inside_node);
        turns.record_turn(&inside_node, pns_turn_record{.options = {candidate}, .turn_count = 1, .decision_count = 0});
        decisions.increment();
        cursor.move_to(&inside_node);
        index.untrack_goal(goal);
        active_goals.erase_active_goal(goal);
        goal_exprs.unset(goal);
        goal_exprs.set(inner_goal, framed_expr{goal_expr, 0});
        active_goals.insert_active_goal(inner_goal);
    }

    void expect_state_before_the_frame() {
        EXPECT_EQ(depth.solver_frame_depth(), base_depth);
        EXPECT_EQ(lineages.find_resolution_lineage(goal, rule_id{0}), candidate);
        EXPECT_EQ(lineages.find_resolution_lineage(goal, rule_id{1}), nullptr);
        EXPECT_EQ(goal_exprs.get(goal), (framed_expr{goal_expr, 0}));
        EXPECT_THROW((void)goal_exprs.get(inner_goal), std::out_of_range);
        EXPECT_TRUE(candidates.get(goal).contains(rule_id{0}));
        EXPECT_FALSE(chosen.try_get(goal).has_value());
        EXPECT_FALSE(units.pop().has_value());
        EXPECT_EQ(offsets.get(candidate), 1u);
        EXPECT_EQ(allocator.peek(), base_allocator_offset);
        EXPECT_FALSE(backlog.is_backlogged_elimination(candidate));
        EXPECT_TRUE(active_goals.is_active_goal(goal));
        EXPECT_FALSE(active_goals.is_active_goal(inner_goal));
        EXPECT_EQ(binding_log.find(globals.globalize(0, 0)), nullptr);
        const expr* x = pool.make_var(0);
        EXPECT_EQ(shared.whnf(framed_expr{x, 0}).skeleton, x);
        EXPECT_THROW((void)owners.find_owner(globals.globalize(0, 0)), std::out_of_range);
        EXPECT_THROW((void)nodes.find_node(candidate), std::out_of_range);
        EXPECT_THROW((void)unifications.find_unification(&inside_node), std::out_of_range);
        EXPECT_TRUE(clashes.get_clashes(goal).empty());
        EXPECT_TRUE(nogood_eliminations.get_nogood_eliminations(goal).empty());
        EXPECT_EQ(turns.find_turn(&inside_node), nullptr);
        EXPECT_EQ(decisions.count(), 0u);
        EXPECT_EQ(cursor.current(), &before_node);
        EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(goal), 1.0);
        EXPECT_EQ(index.count_goals_holding(globals.globalize(0, 0)), 1u);
        auto eliminations = mhu.constrain(candidate);
        EXPECT_NO_THROW(while (!eliminations.done()) eliminations.resume());
    }
};

}

TEST_F(PnsFrameRoundTripIntegrationTest, OnePushAndPopRestoresEveryStore) {
    statistics_hub.push_frame();
    EXPECT_EQ(depth.solver_frame_depth(), base_depth + 1);
    change_every_store();
    statistics_hub.pop_frame();
    expect_state_before_the_frame();
}

TEST_F(PnsFrameRoundTripIntegrationTest, NestedFramesUnwindOneAtATime) {
    statistics_hub.push_frame();
    decisions.increment();
    cursor.move_to(&inside_node);
    statistics_hub.push_frame();
    change_every_store();
    EXPECT_EQ(depth.solver_frame_depth(), base_depth + 2);
    statistics_hub.pop_frame();
    EXPECT_EQ(depth.solver_frame_depth(), base_depth + 1);
    EXPECT_EQ(decisions.count(), 1u);
    EXPECT_EQ(cursor.current(), &inside_node);
    EXPECT_TRUE(active_goals.is_active_goal(goal));
    statistics_hub.pop_frame();
    expect_state_before_the_frame();
}
