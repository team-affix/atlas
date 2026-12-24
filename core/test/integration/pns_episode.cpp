// Integration: one episode of Gallium, run by pns_episode_runner over the components Gallium's manifest wires
// together (unit propagation, turns, the path advancer and frontier budget, MHU, clash recording, resolution).
//
// The contract checked here: an episode spends its budget only on new path nodes and stops exhausted when the budget
// runs out, learning no nogood; the next episode resumes from where the last one stopped; an episode solves the goals
// when its budget suffices; and a goal left without candidates ends the episode in a conflict, recorded for analysis.

#include <cstddef>
#include <cstdint>
#include <string>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_gallium_manifest.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"

namespace {

struct PnsEpisodeIntegrationTest : public ::testing::Test {
    static constexpr uint32_t k_seed = 42;
    static constexpr double k_exploration_constant = 16.0;
    static constexpr double k_grant_k = 0.1;

    test_functors functors;
    expr_pool pool;
    db database;
    initial_goal_exprs initial_goals;

    const expr* atom(const std::string& name) {
        return pool.make_functor(functors.id(name.c_str()), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    // c0 :- c1. c1 :- c2. ... c(length - 1). The goal c0 is solved by `length` unit resolutions.
    void make_chain(size_t length) {
        for (size_t link = 0; link + 1 < length; ++link)
            database.push(rule{atom("c" + std::to_string(link)), {atom("c" + std::to_string(link + 1))}, 0});
        database.push(rule{atom("c" + std::to_string(length - 1)), {}, 0});
        initial_goals.push(atom("c0"));
    }

    dbuct_pns_gallium_manifest make_manifest(uint32_t var_count, size_t budget) {
        return dbuct_pns_gallium_manifest{database, initial_goals, var_count, budget, k_seed,
                                          k_exploration_constant, k_grant_k};
    }
};

}

TEST_F(PnsEpisodeIntegrationTest, AnEpisodeStopsExhaustedAfterItsBudgetOfNewPathNodesAndLearnsNoNogood) {
    make_chain(6);
    dbuct_pns_gallium_manifest manifest = make_manifest(0, 3);
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());

    EXPECT_EQ(manifest.episode_runner_.run(), sim_termination::depth_exceeded);

    ASSERT_NE(manifest.path_cursor_.current(), nullptr);
    EXPECT_EQ(manifest.path_cursor_.current()->depth, 3u);
    EXPECT_EQ(manifest.nogood_store_.find_nogood(manifest.path_cursor_.current()), nullptr);
}

TEST_F(PnsEpisodeIntegrationTest, TheNextEpisodeResumesWhereTheLastStoppedWithAFreshBudget) {
    make_chain(6);
    dbuct_pns_gallium_manifest manifest = make_manifest(0, 3);
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());
    ASSERT_EQ(manifest.episode_runner_.run(), sim_termination::depth_exceeded);

    EXPECT_EQ(manifest.episode_runner_.run(), sim_termination::solved);
    EXPECT_EQ(manifest.path_cursor_.current()->depth, 6u);
}

TEST_F(PnsEpisodeIntegrationTest, AnEpisodeWhoseBudgetSufficesSolvesTheGoals) {
    make_chain(6);
    dbuct_pns_gallium_manifest manifest = make_manifest(0, 6);
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());

    EXPECT_EQ(manifest.episode_runner_.run(), sim_termination::solved);
    EXPECT_EQ(manifest.path_cursor_.current()->depth, 6u);
    EXPECT_TRUE(manifest.active_goals_.empty());
}

TEST_F(PnsEpisodeIntegrationTest, AGoalLeftWithoutCandidatesEndsTheEpisodeInAConflictRecordedForAnalysis) {
    const expr* x = pool.make_var(0);
    database.push(rule{fun("f", {atom("a")}), {}, 0});
    database.push(rule{fun("g", {atom("b")}), {}, 0});
    initial_goals.push(fun("f", {x}));
    initial_goals.push(fun("g", {x}));
    dbuct_pns_gallium_manifest manifest = make_manifest(1, 8);
    ASSERT_TRUE(manifest.initial_goals_activator_.activate_initial_goals_and_candidates());

    EXPECT_EQ(manifest.episode_runner_.run(), sim_termination::conflicted);

    const goal_lineage* conflict_goal = manifest.conflict_goal_recorder_.find_conflict_goal();
    ASSERT_NE(conflict_goal, nullptr);
    EXPECT_EQ(manifest.goal_candidate_rules_.get(conflict_goal).size(), 0u);
    EXPECT_FALSE(manifest.goal_clashes_.get_clashes(conflict_goal).empty());
}
