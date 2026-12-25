// Integration: dbuct_pns_gallium_manifest, the first prefix-nogood solver, wired from real components.
//
// The contract checked here: Gallium finds exactly the solutions ridge finds, reports each model once, reports
// REFUTED only when the goals are refuted (never because an episode spent its budget), and its conflict analysis
// blames forced resolutions on the decisions behind them, so a backjump never skips a branch that holds a solution.

#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_gallium_manifest.hpp"
#include "infrastructure/dbuct_pns_gallium_runtime.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/ridge_runtime.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"

namespace {

using solution = std::vector<const expr*>;

struct solve_record {
    std::vector<solution> solutions;
    bool refuted;
};

struct DbuctPnsGalliumManifestIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 64;
    static constexpr uint32_t k_seed = 42;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 4096;

    // Runs a runtime for at most max_ticks episodes, importing the first var_count variables of each solution into
    // the shared pool so that solutions of different runtimes compare by pointer.
    template<typename Runtime>
    solve_record run(Runtime& runtime, uint32_t var_count, size_t max_ticks) {
        solve_record record{.solutions = {}, .refuted = false};
        for (size_t tick = 0; tick < max_ticks; ++tick) {
            if (!runtime.next()) {
                record.refuted = true;
                return record;
            }
            if (!runtime.solved())
                continue;
            solution found;
            for (uint32_t var = 0; var < var_count; ++var)
                found.push_back(pool.import(runtime.normalize({pool.make_var(var), 0})));
            record.solutions.push_back(found);
        }
        return record;
    }

    dbuct_pns_gallium_runtime make_gallium(uint32_t initial_var_count, size_t budget, uint32_t seed) {
        return dbuct_pns_gallium_runtime{database, initial_goals, initial_var_count, budget, seed,
                                         k_exploration_constant, k_grant_k};
    }

    ridge_runtime make_ridge(uint32_t initial_var_count) {
        return ridge_runtime{database, initial_goals, initial_var_count, k_budget, k_seed, k_exploration_constant};
    }

    std::set<solution> as_set(const std::vector<solution>& solutions) {
        return std::set<solution>(solutions.begin(), solutions.end());
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    expr_pool pool;
};

}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, WiringConstructsWithAnEmptyProblem) {
    EXPECT_NO_THROW((dbuct_pns_gallium_manifest{database, initial_goals, 0, k_budget, k_seed,
                                                k_exploration_constant, k_grant_k}));
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AnEmptyProblemIsSolvedOnceThenRefuted) {
    dbuct_pns_gallium_runtime gallium = make_gallium(0, k_budget, k_seed);
    ASSERT_TRUE(gallium.next());
    EXPECT_TRUE(gallium.solved());
    EXPECT_EQ(gallium.decision_depth(), 0u);
    EXPECT_FALSE(gallium.next());
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AnInitialGoalWithoutCandidatesIsRefuted) {
    initial_goals.push(atom("f"));
    dbuct_pns_gallium_runtime gallium = make_gallium(0, k_budget, k_seed);
    ASSERT_TRUE(gallium.next());
    EXPECT_FALSE(gallium.solved());
    EXPECT_FALSE(gallium.next());
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AChainOfUnitGoalsIsSolvedWithoutADecision) {
    initial_goals.push(atom("f"));
    database.push(rule{atom("f"), {atom("g")}, 0});
    database.push(rule{atom("g"), {}, 0});
    dbuct_pns_gallium_runtime gallium = make_gallium(0, k_budget, k_seed);
    ASSERT_TRUE(gallium.next());
    EXPECT_TRUE(gallium.solved());
    EXPECT_EQ(gallium.decision_depth(), 0u);
    EXPECT_EQ(gallium.resolution_depth(), 2u);
    EXPECT_FALSE(gallium.next());
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, BindingsFlowThroughSubgoals) {
    const expr* first = pool.make_var(0);
    const expr* second = pool.make_var(1);
    database.push(rule{fun("f", {first, second}), {fun("g", {first}), fun("h", {second})}, 0});
    database.push(rule{fun("g", {atom("abc")}), {}, 0});
    database.push(rule{fun("h", {atom("n123")}), {}, 0});
    initial_goals.push(fun("f", {pool.make_var(0), pool.make_var(1)}));
    dbuct_pns_gallium_runtime gallium = make_gallium(2, k_budget, k_seed);
    const solve_record record = run(gallium, 2, k_tick_cap);
    EXPECT_EQ(record.solutions, (std::vector<solution>{{atom("abc"), atom("n123")}}));
    EXPECT_TRUE(record.refuted);
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, EveryGroundFactIsFoundOnceAndThenTheGoalIsRefuted) {
    database.push(rule{fun("f", {atom("a")}), {}, 0});
    database.push(rule{fun("f", {atom("b")}), {}, 0});
    database.push(rule{fun("f", {atom("c")}), {}, 0});
    initial_goals.push(fun("f", {pool.make_var(0)}));
    ridge_runtime ridge = make_ridge(1);
    const solve_record expected = run(ridge, 1, k_tick_cap);
    dbuct_pns_gallium_runtime gallium = make_gallium(1, k_budget, k_seed);
    const solve_record got = run(gallium, 1, k_tick_cap);
    EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions));
    EXPECT_EQ(got.solutions.size(), 3u);
    EXPECT_TRUE(got.refuted);
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, TwoIndependentGoalsYieldTheirCrossProduct) {
    database.push(rule{fun("f", {atom("a")}), {}, 0});
    database.push(rule{fun("f", {atom("b")}), {}, 0});
    database.push(rule{fun("g", {atom("a")}), {}, 0});
    database.push(rule{fun("g", {atom("b")}), {}, 0});
    initial_goals.push(fun("f", {pool.make_var(0)}));
    initial_goals.push(fun("g", {pool.make_var(1)}));
    ridge_runtime ridge = make_ridge(2);
    const solve_record expected = run(ridge, 2, k_tick_cap);
    dbuct_pns_gallium_runtime gallium = make_gallium(2, k_budget, k_seed);
    const solve_record got = run(gallium, 2, k_tick_cap);
    EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions));
    EXPECT_EQ(got.solutions.size(), 4u);
    EXPECT_TRUE(got.refuted);
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, ConflictsPruneToTheSolutionsRidgeFinds) {
    const expr* x = pool.make_var(0);
    database.push(rule{fun("top", {x}), {fun("p", {x}), fun("q", {x})}, 0});
    database.push(rule{fun("p", {atom("a")}), {}, 0});
    database.push(rule{fun("p", {atom("b")}), {}, 0});
    database.push(rule{fun("p", {atom("c")}), {}, 0});
    database.push(rule{fun("q", {atom("a")}), {}, 0});
    database.push(rule{fun("q", {atom("c")}), {}, 0});
    initial_goals.push(fun("top", {pool.make_var(0)}));
    ridge_runtime ridge = make_ridge(1);
    const solve_record expected = run(ridge, 1, k_tick_cap);
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_gallium_runtime gallium = make_gallium(1, k_budget, seed);
        const solve_record got = run(gallium, 1, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions)) << "seed " << seed;
        EXPECT_EQ(got.solutions.size(), 2u) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AnUnsatisfiableConjunctionIsRefutedWithoutSolutions) {
    const expr* x = pool.make_var(0);
    database.push(rule{fun("top", {x}), {fun("p", {x}), fun("q", {x})}, 0});
    database.push(rule{fun("p", {atom("a")}), {}, 0});
    database.push(rule{fun("p", {atom("b")}), {}, 0});
    database.push(rule{fun("q", {atom("c")}), {}, 0});
    database.push(rule{fun("q", {atom("d")}), {}, 0});
    initial_goals.push(fun("top", {pool.make_var(0)}));
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_gallium_runtime gallium = make_gallium(1, k_budget, seed);
        const solve_record got = run(gallium, 1, k_tick_cap);
        EXPECT_TRUE(got.solutions.empty()) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

// e(X) is decided first. Under X = a, d's first option creates g(X, Y), whose head g(b, n) clashes with X = a, so g
// is resolved by its other head as a unit propagation that binds Y = m; then h(Y) has no candidate. The conflict
// depends on the decision on e as well as the one on d, so once both options of d fail, the search must still try
// X = b, where the only solution is. The facts of e are given in both orders, so that some runs try X = a first.
void push_forced_resolution_problem(DbuctPnsGalliumManifestIntegrationTest& test, bool a_first) {
    const expr* x = test.pool.make_var(0);
    const expr* y = test.pool.make_var(1);
    const expr* z = test.pool.make_var(0);
    const char* first_fact = a_first ? "a" : "b";
    const char* second_fact = a_first ? "b" : "a";
    test.database.push(rule{test.fun("e", {test.atom(first_fact)}), {}, 0});
    test.database.push(rule{test.fun("e", {test.atom(second_fact)}), {}, 0});
    test.database.push(rule{test.fun("d", {x}), {test.fun("g", {x, y}), test.fun("h", {y})}, 0});
    test.database.push(rule{test.fun("d", {x}), {test.atom("nope")}, 0});
    test.database.push(rule{test.fun("g", {z, test.atom("m")}), {}, 0});
    test.database.push(rule{test.fun("g", {test.atom("b"), test.atom("n")}), {}, 0});
    test.database.push(rule{test.fun("h", {test.atom("n")}), {}, 0});
    test.initial_goals.push(test.fun("e", {test.pool.make_var(0)}));
    test.initial_goals.push(test.fun("d", {test.pool.make_var(0)}));
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AForcedResolutionIsBlamedOnTheDecisionsBehindItWithAFirst) {
    push_forced_resolution_problem(*this, true);
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_gallium_runtime gallium = make_gallium(1, k_budget, seed);
        const solve_record got = run(gallium, 1, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), (std::set<solution>{{atom("b")}})) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AForcedResolutionIsBlamedOnTheDecisionsBehindItWithBFirst) {
    push_forced_resolution_problem(*this, false);
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_gallium_runtime gallium = make_gallium(1, k_budget, seed);
        const solve_record got = run(gallium, 1, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), (std::set<solution>{{atom("b")}})) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, SpendingTheBudgetNeverRefutesAnInfiniteSearch) {
    const expr* x = pool.make_var(0);
    database.push(rule{fun("nat", {fun("s", {x})}), {fun("nat", {x})}, 0});
    database.push(rule{fun("nat", {atom("z")}), {}, 0});
    initial_goals.push(fun("nat", {pool.make_var(0)}));
    dbuct_pns_gallium_runtime gallium = make_gallium(1, 4, k_seed);
    const solve_record got = run(gallium, 1, k_tick_cap);
    EXPECT_FALSE(got.refuted);
    EXPECT_GE(as_set(got.solutions).size(), 3u);
    EXPECT_EQ(as_set(got.solutions).size(), got.solutions.size()) << "each model is reported once";
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, ALongUnitChainAdvancesAcrossEpisodesUnderASmallBudget) {
    const size_t chain_length = 40;
    std::vector<const expr*> links;
    for (size_t link = 0; link <= chain_length; ++link)
        links.push_back(fun("link", {pool.make_functor(functors.id("n" + std::to_string(link)), {})}));
    for (size_t link = 0; link < chain_length; ++link)
        database.push(rule{links[link], {links[link + 1]}, 0});
    database.push(rule{links[chain_length], {}, 0});
    initial_goals.push(links[0]);
    dbuct_pns_gallium_runtime gallium = make_gallium(0, 3, k_seed);
    const solve_record got = run(gallium, 0, k_tick_cap);
    EXPECT_EQ(got.solutions.size(), 1u);
    EXPECT_TRUE(got.refuted);
}

TEST_F(DbuctPnsGalliumManifestIntegrationTest, AColouringWithManyUnitGoalsReportsEachModelOnce) {
    const char* colours[] = {"r", "g", "b"};
    for (const char* first : colours) {
        for (const char* second : colours) {
            if (first == second)
                continue;
            database.push(rule{fun("neq", {atom(first), atom(second)}), {}, 0});
        }
    }
    database.push(rule{fun("edge", {pool.make_var(0), pool.make_var(1)}), {fun("neq", {pool.make_var(0),
                                                                                         pool.make_var(1)})}, 0});
    // A triangular prism: two triangles, 0-1-2 and 3-4-5, joined by 0-3, 1-4 and 2-5.
    const uint32_t ends[][2] = {{0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}, {0, 3}, {1, 4}, {2, 5}};
    for (const auto& end : ends)
        initial_goals.push(fun("edge", {pool.make_var(end[0]), pool.make_var(end[1])}));
    ridge_runtime ridge = make_ridge(6);
    const solve_record expected = run(ridge, 6, k_tick_cap);
    dbuct_pns_gallium_runtime gallium = make_gallium(6, k_budget, k_seed);
    const solve_record got = run(gallium, 6, k_tick_cap);
    EXPECT_EQ(got.solutions.size(), as_set(got.solutions).size());
    EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions));
    EXPECT_TRUE(got.refuted);
}
