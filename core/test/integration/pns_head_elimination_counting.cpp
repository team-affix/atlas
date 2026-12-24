// Integration: Gallium's head-elimination counting, fed through the slots of the real activation and elimination
// components (candidate_activator, MHU, elimination_router, candidate_deactivator).
//
// The contract checked here: a goal's survivor fraction is the share of its candidates still linked after head
// unification, so it falls when the shared bindings eliminate a candidate, ignores candidates eliminated outside the
// router (as nogood filtering does), and a popped frame restores it.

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
#include "infrastructure/pns_candidate_counting_activator.hpp"
#include "infrastructure/pns_head_elimination_counting_deactivator.hpp"
#include "infrastructure/pns_head_elimination_counts.hpp"
#include "infrastructure/pns_survivor_counting_linker.hpp"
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
using candidate_deactivator_t = candidate_deactivator<dbuct_candidate_frame_offsets, dbuct_goal_candidate_rules>;
using counting_deactivator_t = pns_head_elimination_counting_deactivator<pns_head_elimination_counts,
                                                                         candidate_deactivator_t>;
using counting_linker_t = pns_survivor_counting_linker<dbuct_goal_candidate_rules, pns_head_elimination_counts>;
using candidate_activator_t = candidate_activator<dbuct_frame_bump_allocator, dbuct_candidate_frame_offsets, mhu_t,
                                                  dbuct_elimination_backlog, dbuct_goal_exprs, db,
                                                  counting_linker_t>;
using counting_activator_t = pns_candidate_counting_activator<pns_head_elimination_counts, candidate_activator_t>;
using router_t = elimination_router<dbuct_goal_candidate_rules, pns_active_goals, dbuct_elimination_backlog,
                                    counting_deactivator_t>;

struct PnsHeadEliminationCountingIntegrationTest : public ::testing::Test {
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
    pns_head_elimination_counts counts;
    mhu_t mhu{shared, shared, lineages, pool, globals, local_pool, local_pool, local_pool, local_factory, unifiers,
              candidates};
    candidate_deactivator_t deactivator{offsets, candidates};
    counting_deactivator_t counting_deactivator{counts, deactivator};
    counting_linker_t counting_linker{candidates, counts};
    candidate_activator_t activator{allocator, offsets, mhu, backlog, goal_exprs, database, counting_linker};
    counting_activator_t counting_activator{counts, activator};
    router_t router{candidates, active_goals, backlog, counting_deactivator};

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    // Activates a goal at frame 0 and offers it every rule in the list, as goal activation does.
    const goal_lineage* activate(uint32_t index, const expr* goal, const std::vector<rule_id>& rules) {
        const goal_lineage* gl = lineages.make_goal_lineage(nullptr, index);
        goal_exprs.set(gl, framed_expr{goal, 0});
        candidates.insert(gl);
        active_goals.insert_active_goal(gl);
        for (const rule_id rid : rules)
            counting_activator.activate(lineages.make_resolution_lineage(gl, rid));
        return gl;
    }

    // Commits a resolution's bindings and routes every candidate they eliminate, as an episode does.
    void constrain_and_route(const resolution_lineage* rl) {
        auto eliminations = mhu.constrain(rl);
        while (!eliminations.done()) {
            eliminations.resume();
            if (eliminations.has_yield())
                router.route(eliminations.consume_yield());
        }
    }

    void push_frames() {
        counts.push_frame();
        candidates.push_frame();
        offsets.push_frame();
        allocator.push_frame();
        backlog.push_frame();
        goal_exprs.push_frame();
        active_goals.push_frame();
        shared.push_frame();
        mhu.push_frame();
    }

    void pop_frames() {
        mhu.pop_frame();
        shared.pop_frame();
        active_goals.pop_frame();
        goal_exprs.pop_frame();
        backlog.pop_frame();
        allocator.pop_frame();
        offsets.pop_frame();
        candidates.pop_frame();
        counts.pop_frame();
    }

    double linked_share(const goal_lineage* gl, size_t offered) {
        return static_cast<double>(candidates.get(gl).size()) / static_cast<double>(offered);
    }
};

}

TEST_F(PnsHeadEliminationCountingIntegrationTest, AfterActivationAGoalsFractionIsTheShareOfItsHeadsThatUnify) {
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id p_b = database.push(rule{fun("p", {atom("b")}), {}, 0});
    const rule_id p_y = database.push(rule{fun("p", {pool.make_var(0)}), {}, 0});
    const goal_lineage* goal = activate(0, fun("p", {atom("c")}), {p_a, p_b, p_y});
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(goal), 1.0 / 3.0);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(goal), linked_share(goal, 3));
}

TEST_F(PnsHeadEliminationCountingIntegrationTest, ASharedBindingThatEliminatesACandidateLowersItsGoalsFraction) {
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{fun("q", {atom("b")}), {}, 0});
    const expr* x = pool.make_var(0);
    const goal_lineage* p_x = activate(0, fun("p", {x}), {p_a});
    const goal_lineage* q_x = activate(1, fun("q", {x}), {q_a, q_b});
    ASSERT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 1.0);

    constrain_and_route(lineages.make_resolution_lineage(p_x, p_a));

    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 0.5);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), linked_share(q_x, 2));
}

TEST_F(PnsHeadEliminationCountingIntegrationTest, ACandidateDeactivatedOutsideTheRouterIsNotCounted) {
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{fun("q", {atom("b")}), {}, 0});
    const goal_lineage* q_x = activate(0, fun("q", {pool.make_var(0)}), {q_a, q_b});

    const resolution_lineage* filtered = lineages.make_resolution_lineage(q_x, q_b);
    mhu.remove_head(filtered);
    deactivator.deactivate(filtered);

    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 1.0);
    EXPECT_EQ(candidates.get(q_x).size(), 1u);
}

TEST_F(PnsHeadEliminationCountingIntegrationTest, PoppingTheFramesRestoresTheFractionBeforeTheElimination) {
    const rule_id p_a = database.push(rule{fun("p", {atom("a")}), {}, 0});
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{fun("q", {atom("b")}), {}, 0});
    const expr* x = pool.make_var(0);
    const goal_lineage* p_x = activate(0, fun("p", {x}), {p_a});
    const goal_lineage* q_x = activate(1, fun("q", {x}), {q_a, q_b});

    push_frames();
    constrain_and_route(lineages.make_resolution_lineage(p_x, p_a));
    ASSERT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 0.5);
    pop_frames();

    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 1.0);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), linked_share(q_x, 2));
}

TEST_F(PnsHeadEliminationCountingIntegrationTest, CandidatesActivatedInsideAPoppedFrameAreForgotten) {
    const rule_id q_a = database.push(rule{fun("q", {atom("a")}), {}, 0});
    const rule_id q_b = database.push(rule{fun("q", {atom("b")}), {}, 0});
    const rule_id r_a = database.push(rule{fun("r", {atom("a")}), {}, 0});
    const goal_lineage* q_x = activate(0, fun("q", {atom("a")}), {q_a, q_b});
    ASSERT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 0.5);

    push_frames();
    const goal_lineage* r_x = activate(1, fun("r", {atom("b")}), {r_a});
    ASSERT_DOUBLE_EQ(counts.find_survivor_fraction(r_x), 0.0);
    pop_frames();

    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(q_x), 0.5);
    EXPECT_THROW(counts.find_survivor_fraction(r_x), std::out_of_range);
}
