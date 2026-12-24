// Integration: retraction after an episode, by dbuct_pns_retractor over the real DBUCT (its terminator, frame stack
// and value-stack controller) and the real solver frames behind pns_goal_statistics_frame_hub, as Gallium's manifest
// wires them. The episode before it runs over the same manifest's real components.
//
// The contract checked here: DBUCT backs up to at most the turns kept, the solver pops frames until it holds exactly
// as many as DBUCT, and the popped turns are undone everywhere: the path, the decision count, the active goals.

#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_gallium_manifest.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"

namespace {

struct DbuctPnsRetractionIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 16;
    static constexpr uint32_t k_seed = 42;
    static constexpr double k_exploration_constant = 16.0;
    static constexpr double k_grant_k = 0.1;

    test_functors functors;
    expr_pool pool;
    db database;
    initial_goal_exprs initial_goals;

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    // f(X), g(Y) with two facts each: solving takes two decisions.
    DbuctPnsRetractionIntegrationTest() {
        database.push(rule{fun("f", {atom("a")}), {}, 0});
        database.push(rule{fun("f", {atom("b")}), {}, 0});
        database.push(rule{fun("g", {atom("a")}), {}, 0});
        database.push(rule{fun("g", {atom("b")}), {}, 0});
        initial_goals.push(fun("f", {pool.make_var(0)}));
        initial_goals.push(fun("g", {pool.make_var(1)}));
    }

    dbuct_pns_gallium_manifest make_manifest() {
        return dbuct_pns_gallium_manifest{database, initial_goals, 2, k_budget, k_seed, k_exploration_constant,
                                          k_grant_k};
    }
};

}

TEST_F(DbuctPnsRetractionIntegrationTest, RetractingToNoTurnsUndoesEveryTurnOfTheEpisode) {
    dbuct_pns_gallium_manifest manifest = make_manifest();
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());
    const size_t base_depth = manifest.solver_frame_depth_tracker_.solver_frame_depth();
    ASSERT_EQ(manifest.episode_runner_.run(), sim_termination::solved);
    ASSERT_EQ(manifest.decision_counter_.count(), 2u);
    ASSERT_EQ(manifest.solver_frame_depth_tracker_.solver_frame_depth(), base_depth + 2);

    manifest.retractor_.retract(0.0, 0);

    EXPECT_EQ(manifest.dbuct_.frame_stack.size(), 1u);
    EXPECT_EQ(manifest.solver_frame_depth_tracker_.solver_frame_depth(), base_depth);
    EXPECT_EQ(manifest.path_cursor_.current(), nullptr);
    EXPECT_EQ(manifest.decision_counter_.count(), 0u);
    EXPECT_EQ(manifest.active_goals_.list_active_goals().size(), 2u);
}

TEST_F(DbuctPnsRetractionIntegrationTest, RetractingToOneTurnKeepsTheSolverFramesInStepWithDbuct) {
    dbuct_pns_gallium_manifest manifest = make_manifest();
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());
    ASSERT_EQ(manifest.episode_runner_.run(), sim_termination::solved);

    manifest.retractor_.retract(0.0, 1);

    const size_t kept_turns = manifest.dbuct_.frame_stack.size() - 1;
    EXPECT_LE(kept_turns, 1u);
    EXPECT_EQ(manifest.solver_frame_depth_tracker_.solver_frame_depth(), manifest.dbuct_.frame_stack.size());
    EXPECT_EQ(manifest.decision_counter_.count(), kept_turns);
    EXPECT_EQ(manifest.active_goals_.list_active_goals().size(), 2u - kept_turns);
}
