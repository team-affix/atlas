// Integration: dbuct_pns_uranium_manifest, Gallium's search with trimming below each learned nogood, wired from real
// components.
//
// The contract checked here: nothing trimmed can be reached again, so Uranium finds exactly the solutions Gallium
// finds, reports each once, ends the same way, and does trim. Runs are not compared episode by episode: both solvers
// break goal ties by lineage address, so two runs of either one with the same seed can search in different orders.

#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_gallium_runtime.hpp"
#include "infrastructure/dbuct_pns_uranium_manifest.hpp"
#include "infrastructure/dbuct_pns_uranium_runtime.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"

namespace {

using solution = std::vector<const expr*>;

struct solve_record {
    std::vector<solution> solutions;
    bool refuted;
};

struct DbuctPnsUraniumManifestIntegrationTest : public ::testing::Test {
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

    dbuct_pns_uranium_runtime make_uranium(uint32_t initial_var_count, size_t budget, uint32_t seed) {
        return dbuct_pns_uranium_runtime{database, initial_goals, initial_var_count, budget, seed,
                                         k_exploration_constant, k_grant_k};
    }

    // Runs Gallium, then Uranium, and expects Uranium to report each of Gallium's solutions once, nothing else, and
    // to end the same way. Returns what Uranium trimmed.
    dbuct_pns_trim_totals expect_gallium_solutions(uint32_t var_count, size_t budget, uint32_t seed) {
        dbuct_pns_gallium_runtime gallium = make_gallium(var_count, budget, seed);
        dbuct_pns_uranium_runtime uranium = make_uranium(var_count, budget, seed);
        const solve_record expected = run(gallium, var_count, k_tick_cap);
        const solve_record got = run(uranium, var_count, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions)) << "seed " << seed;
        EXPECT_EQ(got.solutions.size(), as_set(got.solutions).size()) << "seed " << seed;
        EXPECT_EQ(got.refuted, expected.refuted) << "seed " << seed;
        return uranium.trim_totals();
    }

    std::set<solution> as_set(const std::vector<solution>& solutions) {
        return std::set<solution>(solutions.begin(), solutions.end());
    }

    void push_prism_colouring() {
        const char* colours[] = {"r", "g", "b"};
        for (const char* first : colours) {
            for (const char* second : colours) {
                if (first == second)
                    continue;
                database.push(rule{fun("neq", {atom(first), atom(second)}), {}, 0});
            }
        }
        database.push(rule{fun("edge", {pool.make_var(0), pool.make_var(1)}),
                           {fun("neq", {pool.make_var(0), pool.make_var(1)})}, 0});
        // A triangular prism: two triangles, 0-1-2 and 3-4-5, joined by 0-3, 1-4 and 2-5.
        const uint32_t ends[][2] = {{0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}, {0, 3}, {1, 4}, {2, 5}};
        for (const auto& end : ends)
            initial_goals.push(fun("edge", {pool.make_var(end[0]), pool.make_var(end[1])}));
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

TEST_F(DbuctPnsUraniumManifestIntegrationTest, WiringConstructsWithAnEmptyProblem) {
    EXPECT_NO_THROW((dbuct_pns_uranium_manifest{database, initial_goals, 0, k_budget, k_seed,
                                                k_exploration_constant, k_grant_k}));
}

TEST_F(DbuctPnsUraniumManifestIntegrationTest, NothingIsTrimmedBeforeASearchStarts) {
    dbuct_pns_uranium_runtime uranium = make_uranium(0, k_budget, k_seed);
    EXPECT_EQ(uranium.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0}));
}

TEST_F(DbuctPnsUraniumManifestIntegrationTest, AColouringYieldsGalliumsModelsEachOnceWhileTrimming) {
    push_prism_colouring();
    for (uint32_t seed = 0; seed < 8; ++seed) {
        const dbuct_pns_trim_totals totals = expect_gallium_solutions(6, k_budget, seed);
        EXPECT_GT(totals.nogoods, 0u) << "seed " << seed;
        EXPECT_GT(totals.path_nodes, 0u) << "seed " << seed;
        EXPECT_GT(totals.tree_nodes, 0u) << "seed " << seed;
    }
}

TEST_F(DbuctPnsUraniumManifestIntegrationTest, AColouringUnderASmallBudgetYieldsGalliumsModelsEachOnce) {
    push_prism_colouring();
    for (uint32_t seed = 0; seed < 8; ++seed)
        expect_gallium_solutions(6, 3, seed);
}

// The problem of Gallium's AForcedResolutionIsBlamedOnTheDecisionsBehindIt tests: a backjump that blamed too few
// decisions would trim the branch holding the only solution.
TEST_F(DbuctPnsUraniumManifestIntegrationTest, AForcedResolutionProblemYieldsItsOnlySolutionThenIsRefuted) {
    const expr* x = pool.make_var(0);
    const expr* y = pool.make_var(1);
    database.push(rule{fun("e", {atom("a")}), {}, 0});
    database.push(rule{fun("e", {atom("b")}), {}, 0});
    database.push(rule{fun("d", {x}), {fun("g", {x, y}), fun("h", {y})}, 0});
    database.push(rule{fun("d", {x}), {atom("nope")}, 0});
    database.push(rule{fun("g", {pool.make_var(0), atom("m")}), {}, 0});
    database.push(rule{fun("g", {atom("b"), atom("n")}), {}, 0});
    database.push(rule{fun("h", {atom("n")}), {}, 0});
    initial_goals.push(fun("e", {pool.make_var(0)}));
    initial_goals.push(fun("d", {pool.make_var(0)}));
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_uranium_runtime uranium = make_uranium(1, k_budget, seed);
        const solve_record got = run(uranium, 1, k_tick_cap);
        EXPECT_EQ(got.solutions, (std::vector<solution>{{atom("b")}})) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

TEST_F(DbuctPnsUraniumManifestIntegrationTest, TrimmingNeverRefutesAnInfiniteSearch) {
    const expr* x = pool.make_var(0);
    database.push(rule{fun("nat", {fun("s", {x})}), {fun("nat", {x})}, 0});
    database.push(rule{fun("nat", {atom("z")}), {}, 0});
    initial_goals.push(fun("nat", {pool.make_var(0)}));
    dbuct_pns_uranium_runtime uranium = make_uranium(1, 4, k_seed);
    const solve_record got = run(uranium, 1, k_tick_cap);
    EXPECT_FALSE(got.refuted);
    EXPECT_GE(as_set(got.solutions).size(), 3u);
    EXPECT_EQ(as_set(got.solutions).size(), got.solutions.size()) << "each model is reported once";
}
