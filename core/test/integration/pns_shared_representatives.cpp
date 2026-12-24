// Integration: Gallium's shared-representative tracking, fed through the real binding and goal-activation slots.
// MHU commits a resolution's bindings through pns_representative_tracking_binder and pns_owner_recording_binder into
// the shared pns_bind_map; goals enter and leave through pns_representative_tracking_active_goals; the index reads
// representatives through pns_representative_collector, and pns_shared_degree_finder reads the index.
//
// The contract checked here: two goals share a representative when their variables reach the same unbound variable
// through the shared bindings, at any functor depth, so a committed resolution that joins or grounds variables
// changes the degrees accordingly; every binding still gets its owner; popped frames restore the degrees.

#include <cstdint>
#include <gtest/gtest.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/dbuct_goal_candidate_rules.hpp"
#include "infrastructure/dbuct_goal_exprs.hpp"
#include "infrastructure/dbuct_mhu_elimination_generator.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/lineage_pool.hpp"
#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_bind_map.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_owner_recording_binder.hpp"
#include "infrastructure/pns_path_cursor.hpp"
#include "infrastructure/pns_representative_collector.hpp"
#include "infrastructure/pns_representative_tracking_active_goals.hpp"
#include "infrastructure/pns_representative_tracking_binder.hpp"
#include "infrastructure/pns_shared_degree_finder.hpp"
#include "infrastructure/pns_shared_representatives.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

namespace {

using shared_bind_map_t = pns_bind_map<globalizer>;
using local_bind_map_t = dbuct_bind_map<globalizer>;
using local_pool_t = pool_allocator<local_bind_map_t>;
using collector_t = pns_representative_collector<shared_bind_map_t, globalizer>;
using index_t = pns_shared_representatives<dbuct_goal_exprs, collector_t>;
using degree_finder_t = pns_shared_degree_finder<index_t, index_t>;
using tracking_goals_t = pns_representative_tracking_active_goals<pns_active_goals, index_t, index_t,
                                                                  pns_active_goals>;
using owner_binder_t = pns_owner_recording_binder<pns_path_cursor, pns_binding_owners, shared_bind_map_t>;
using tracking_binder_t = pns_representative_tracking_binder<owner_binder_t, index_t>;
using mhu_t = dbuct_mhu_elimination_generator<
    local_bind_map_t, tracking_binder_t, shared_bind_map_t, local_pool_t, local_pool_t, local_pool_t,
    dbuct_bind_map_factory<globalizer>, unifier<globalizer, local_bind_map_t>,
    unifier_factory<globalizer, local_bind_map_t>, lineage_pool, expr_pool, globalizer, dbuct_goal_candidate_rules>;

struct PnsSharedRepresentativesIntegrationTest : public ::testing::Test {
    test_functors functors;
    expr_pool pool;
    globalizer globals;
    shared_bind_map_t shared{globals};
    dbuct_bind_map_factory<globalizer> local_factory{globals};
    local_pool_t local_pool;
    unifier_factory<globalizer, local_bind_map_t> unifiers{globals};
    lineage_pool lineages;
    ra_rule_id_set_factory rule_sets;
    dbuct_goal_candidate_rules candidates{rule_sets};
    dbuct_goal_exprs goal_exprs;
    pns_active_goals active_goals;
    pns_path_cursor cursor;
    pns_binding_owners owners;
    collector_t collector{shared, globals};
    index_t index{goal_exprs, collector};
    degree_finder_t degrees{index, index};
    tracking_goals_t tracking_goals{active_goals, index, index, active_goals};
    owner_binder_t owner_binder{cursor, owners, shared};
    tracking_binder_t tracking_binder{owner_binder, index};
    mhu_t mhu{tracking_binder, shared, lineages, pool, globals, local_pool, local_pool, local_pool, local_factory,
              unifiers, candidates};
    pns_path resolving_node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    uint32_t next_goal_index = 0;

    const expr* var(uint32_t index) {
        return pool.make_var(index);
    }

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    // Activates a goal at frame 0, as goal activation does: its expression first, then the active-goal slot.
    const goal_lineage* activate(const expr* goal) {
        const goal_lineage* gl = lineages.make_goal_lineage(nullptr, next_goal_index++);
        goal_exprs.set(gl, framed_expr{goal, 0});
        candidates.insert(gl);
        tracking_goals.insert_active_goal(gl);
        return gl;
    }

    // Resolves a fresh goal against one head framed at offset 100 and commits its bindings at resolving_node.
    void resolve(const expr* goal, const expr* head) {
        const goal_lineage* gl = activate(goal);
        const resolution_lineage* rl = lineages.make_resolution_lineage(gl, rule_id{0});
        candidates.link_goal_candidate(gl, rule_id{0});
        ASSERT_TRUE(mhu.try_add_head(rl, framed_expr{goal, 0}, framed_expr{head, 100}));
        cursor.move_to(&resolving_node);
        auto eliminations = mhu.constrain(rl);
        while (!eliminations.done())
            eliminations.resume();
        tracking_goals.erase_active_goal(gl);
    }

    void push_frames() {
        index.push_frame();
        active_goals.push_frame();
        goal_exprs.push_frame();
        candidates.push_frame();
        owners.push_frame();
        shared.push_frame();
        mhu.push_frame();
    }

    void pop_frames() {
        mhu.pop_frame();
        shared.pop_frame();
        owners.pop_frame();
        candidates.pop_frame();
        goal_exprs.pop_frame();
        active_goals.pop_frame();
        index.pop_frame();
    }
};

}

TEST_F(PnsSharedRepresentativesIntegrationTest, GoalsReachingTheSameVariableShareIt) {
    const goal_lineage* p_x = activate(fun("p", {var(0)}));
    const goal_lineage* q_y = activate(fun("q", {var(1)}));
    const goal_lineage* r_f_x = activate(fun("r", {fun("f", {var(0)})}));
    EXPECT_EQ(degrees.find_shared_degree(p_x), 1u);
    EXPECT_EQ(degrees.find_shared_degree(q_y), 0u);
    EXPECT_EQ(degrees.find_shared_degree(r_f_x), 1u);
}

TEST_F(PnsSharedRepresentativesIntegrationTest, AResolutionThatJoinsTwoVariablesMakesTheirGoalsShare) {
    const goal_lineage* p_x = activate(fun("p", {var(0)}));
    const goal_lineage* q_y = activate(fun("q", {var(1)}));
    ASSERT_EQ(degrees.find_shared_degree(p_x), 0u);

    resolve(fun("s", {var(0), var(1)}), fun("s", {var(0), var(0)}));

    EXPECT_EQ(degrees.find_shared_degree(p_x), 1u);
    EXPECT_EQ(degrees.find_shared_degree(q_y), 1u);
}

TEST_F(PnsSharedRepresentativesIntegrationTest, AVariableBoundToAFunctorSharesTheVariablesInsideIt) {
    const goal_lineage* p_x = activate(fun("p", {var(0)}));
    const goal_lineage* q_w = activate(fun("q", {var(3)}));

    resolve(fun("s", {var(0), var(3)}), fun("s", {fun("g", {fun("h", {var(0)})}), var(0)}));

    EXPECT_EQ(degrees.find_shared_degree(p_x), 1u);
    EXPECT_EQ(degrees.find_shared_degree(q_w), 1u);
}

TEST_F(PnsSharedRepresentativesIntegrationTest, AResolutionThatGroundsAVariableEndsTheSharingThroughIt) {
    const goal_lineage* p_x = activate(fun("p", {var(0)}));
    const goal_lineage* q_x = activate(fun("q", {var(0)}));
    ASSERT_EQ(degrees.find_shared_degree(p_x), 1u);

    resolve(fun("s", {var(0)}), fun("s", {atom("a")}));

    EXPECT_EQ(degrees.find_shared_degree(p_x), 0u);
    EXPECT_EQ(degrees.find_shared_degree(q_x), 0u);
}

TEST_F(PnsSharedRepresentativesIntegrationTest, EveryBindingStillGetsTheNodeThatMadeItAsOwner) {
    activate(fun("p", {var(0)}));
    resolve(fun("s", {var(0)}), fun("s", {atom("a")}));
    EXPECT_EQ(owners.find_owner(globals.globalize(0, 0)), &resolving_node);
}

TEST_F(PnsSharedRepresentativesIntegrationTest, PoppingTheFramesRestoresTheDegreesBeforeTheResolution) {
    const goal_lineage* p_x = activate(fun("p", {var(0)}));
    const goal_lineage* q_y = activate(fun("q", {var(1)}));

    push_frames();
    resolve(fun("s", {var(0), var(1)}), fun("s", {var(0), var(0)}));
    const goal_lineage* r_x = activate(fun("r", {var(0)}));
    ASSERT_EQ(degrees.find_shared_degree(p_x), 2u);
    pop_frames();

    EXPECT_EQ(degrees.find_shared_degree(p_x), 0u);
    EXPECT_EQ(degrees.find_shared_degree(q_y), 0u);
    EXPECT_EQ(degrees.find_shared_degree(r_x), 0u);
    EXPECT_FALSE(active_goals.is_active_goal(r_x));
}
