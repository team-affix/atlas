// Integration: Gallium's clash recording in the real activation and elimination paths. candidate_activator adds
// heads through pns_clash_recording_head_adder over the real MHU; eliminations MHU yields are routed through
// pns_clash_recording_router over the real elimination_router; both find a candidate's goal and head through
// pns_resolution_unification_finder over the real goal expressions, rules and candidate frame offsets.
//
// The contract checked here: every candidate eliminated by unification, at activation or by a committed binding,
// is recorded against its goal with the goal and head it failed to unify, the head framed where it was activated,
// and the path node the search was at; candidates that unify are not recorded; popped frames forget the clashes.

#include <cstdint>
#include <gtest/gtest.h>
#include "infrastructure/candidate_activator.hpp"
#include "infrastructure/candidate_deactivator.hpp"
#include "infrastructure/coroutine.hpp"
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/dbuct_candidate_frame_offsets.hpp"
#include "infrastructure/dbuct_elimination_backlog.hpp"
#include "infrastructure/dbuct_frame_bump_allocator.hpp"
#include "infrastructure/dbuct_goal_candidate_rules.hpp"
#include "infrastructure/dbuct_goal_exprs.hpp"
#include "infrastructure/dbuct_mhu_elimination_generator.hpp"
#include "infrastructure/elimination_router.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/lineage_pool.hpp"
#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_bind_map.hpp"
#include "infrastructure/pns_clash_recording_head_adder.hpp"
#include "infrastructure/pns_clash_recording_router.hpp"
#include "infrastructure/pns_goal_clashes.hpp"
#include "infrastructure/pns_path_cursor.hpp"
#include "infrastructure/pns_resolution_unification_finder.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

namespace {

using shared_bind_map_t = pns_bind_map<globalizer>;
using local_bind_map_t = dbuct_bind_map<globalizer>;
using local_pool_t = pool_allocator<local_bind_map_t>;
using mhu_t = dbuct_mhu_elimination_generator<
    local_bind_map_t, shared_bind_map_t, shared_bind_map_t, local_pool_t, local_pool_t, local_pool_t,
    dbuct_bind_map_factory<globalizer>, unifier<globalizer, local_bind_map_t>,
    unifier_factory<globalizer, local_bind_map_t>, lineage_pool, expr_pool, globalizer, dbuct_goal_candidate_rules>;
using head_adder_t = pns_clash_recording_head_adder<mhu_t, pns_path_cursor, pns_goal_clashes>;
using candidate_activator_t = candidate_activator<dbuct_frame_bump_allocator, dbuct_candidate_frame_offsets,
                                                  head_adder_t, dbuct_elimination_backlog, dbuct_goal_exprs, db,
                                                  dbuct_goal_candidate_rules>;
using candidate_deactivator_t = candidate_deactivator<dbuct_candidate_frame_offsets, dbuct_goal_candidate_rules>;
using router_t = elimination_router<dbuct_goal_candidate_rules, pns_active_goals, dbuct_elimination_backlog,
                                    candidate_deactivator_t>;
using finder_t = pns_resolution_unification_finder<dbuct_goal_exprs, db, dbuct_candidate_frame_offsets>;
using recording_router_t = pns_clash_recording_router<finder_t, router_t, pns_path_cursor, pns_goal_clashes>;

struct PnsClashRecordingIntegrationTest : public ::testing::Test {
    test_functors functors;
    expr_pool pool;
    db database;
    globalizer globals;
    shared_bind_map_t shared{globals};
    dbuct_bind_map_factory<globalizer> local_factory{globals};
    local_pool_t local_pool;
    unifier_factory<globalizer, local_bind_map_t> unifiers{globals};
    lineage_pool lineages;
    ra_rule_id_set_factory rule_sets;
    dbuct_goal_candidate_rules candidates{rule_sets};
    dbuct_goal_exprs goal_exprs;
    dbuct_candidate_frame_offsets offsets;
    dbuct_frame_bump_allocator allocator{1};
    dbuct_elimination_backlog backlog;
    pns_active_goals active_goals;
    pns_path_cursor cursor;
    pns_goal_clashes clashes;
    mhu_t mhu{shared, shared, lineages, pool, globals, local_pool, local_pool, local_pool, local_factory, unifiers,
              candidates};
    head_adder_t head_adder{mhu, cursor, clashes};
    candidate_activator_t activator{allocator, offsets, head_adder, backlog, goal_exprs, database, candidates};
    candidate_deactivator_t deactivator{offsets, candidates};
    router_t router{candidates, active_goals, backlog, deactivator};
    finder_t finder{goal_exprs, database, offsets};
    recording_router_t recording_router{finder, router, cursor, clashes};
    pns_path activation_node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path binding_node{.parent = &activation_node, .resolution = nullptr, .depth = 2};

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const goal_lineage* activate(uint32_t index, const expr* goal, const std::vector<rule_id>& rules) {
        const goal_lineage* gl = lineages.make_goal_lineage(nullptr, index);
        goal_exprs.set(gl, framed_expr{goal, 0});
        candidates.insert(gl);
        active_goals.insert_active_goal(gl);
        for (const rule_id rid : rules)
            activator.activate(lineages.make_resolution_lineage(gl, rid));
        return gl;
    }

    void constrain_and_route(const resolution_lineage* rl) {
        auto eliminations = mhu.constrain(rl);
        while (!eliminations.done()) {
            eliminations.resume();
            if (eliminations.has_yield())
                recording_router.route(eliminations.consume_yield());
        }
    }

    void push_frames() {
        clashes.push_frame();
        candidates.push_frame();
        offsets.push_frame();
        allocator.push_frame();
        backlog.push_frame();
        goal_exprs.push_frame();
        active_goals.push_frame();
        shared.push_frame();
        mhu.push_frame();
        cursor.push_frame();
    }

    void pop_frames() {
        cursor.pop_frame();
        mhu.pop_frame();
        shared.pop_frame();
        active_goals.pop_frame();
        goal_exprs.pop_frame();
        backlog.pop_frame();
        allocator.pop_frame();
        offsets.pop_frame();
        candidates.pop_frame();
        clashes.pop_frame();
    }
};

}

TEST_F(PnsClashRecordingIntegrationTest, AHeadThatFailsToUnifyAtActivationIsRecordedWhereItWasFramed) {
    const expr* p_b_head = fun("p", {atom("b")});
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id p_b = database.push(rule{p_b_head, {}, 0});
    cursor.move_to(&activation_node);
    const uint32_t p_b_offset = allocator.peek();
    const expr* goal_expr = fun("p", {atom("a")});
    const goal_lineage* goal = activate(0, goal_expr, {p_b, p_a});

    const pns_clash expected{.unification = {.goal = {goal_expr, 0}, .head = {p_b_head, p_b_offset}},
                             .node = &activation_node};
    EXPECT_EQ(clashes.get_clashes(goal), (std::vector<pns_clash>{expected}));
    EXPECT_EQ(candidates.get(goal).size(), 1u);
}

TEST_F(PnsClashRecordingIntegrationTest, ACandidateEliminatedByACommittedBindingIsRecordedAtTheNodeOfTheBinding) {
    const expr* q_b_head = fun("q", {atom("b")});
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{q_b_head, {}, 0});
    const expr* x = pool.make_var(0);
    const expr* q_x = fun("q", {x});
    cursor.move_to(&activation_node);
    const goal_lineage* p_goal = activate(0, fun("p", {x}), {p_a});
    const goal_lineage* q_goal = activate(1, q_x, {q_a, q_b});
    const resolution_lineage* q_b_candidate = lineages.make_resolution_lineage(q_goal, q_b);
    const uint32_t q_b_offset = offsets.get(q_b_candidate);
    ASSERT_TRUE(clashes.get_clashes(q_goal).empty());

    cursor.move_to(&binding_node);
    constrain_and_route(lineages.make_resolution_lineage(p_goal, p_a));

    const pns_clash expected{.unification = {.goal = {q_x, 0}, .head = {q_b_head, q_b_offset}},
                             .node = &binding_node};
    EXPECT_EQ(clashes.get_clashes(q_goal), (std::vector<pns_clash>{expected}));
    EXPECT_FALSE(candidates.get(q_goal).contains(q_b));
}

TEST_F(PnsClashRecordingIntegrationTest, HeadsThatUnifyAreNotRecorded) {
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id p_y = database.push(rule{fun("p", {pool.make_var(0)}), {}, 0});
    cursor.move_to(&activation_node);
    const goal_lineage* goal = activate(0, fun("p", {pool.make_var(0)}), {p_a, p_y});
    EXPECT_TRUE(clashes.get_clashes(goal).empty());
    EXPECT_EQ(candidates.get(goal).size(), 2u);
}

TEST_F(PnsClashRecordingIntegrationTest, PoppingTheFramesForgetsTheClashesRecordedInside) {
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{fun("q", {atom("b")}), {}, 0});
    const expr* x = pool.make_var(0);
    cursor.move_to(&activation_node);
    const goal_lineage* p_goal = activate(0, fun("p", {x}), {p_a});
    const goal_lineage* q_goal = activate(1, fun("q", {x}), {q_a, q_b});

    push_frames();
    cursor.move_to(&binding_node);
    constrain_and_route(lineages.make_resolution_lineage(p_goal, p_a));
    ASSERT_EQ(clashes.get_clashes(q_goal).size(), 1u);
    pop_frames();

    EXPECT_TRUE(clashes.get_clashes(q_goal).empty());
    EXPECT_TRUE(candidates.get(q_goal).contains(q_b));
    EXPECT_EQ(cursor.current(), &activation_node);
}
