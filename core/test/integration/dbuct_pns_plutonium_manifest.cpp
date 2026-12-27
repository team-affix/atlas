// Integration: dbuct_pns_plutonium_manifest, Uranium's search over file-backed path and tree stores, wired from real
// components.
//
// The contract checked here: the stores hold what Uranium's hash tables hold, and paging out loses nothing, so
// Plutonium finds exactly the solutions Uranium finds, reports each once, ends the same way, and trims. This holds
// with a budget nothing reaches and with a budget of one byte, under which every chunk touched in an episode is paged
// out after it. Runs are not compared episode by episode: both solvers break goal ties by lineage address, so two
// runs of either one with the same seed can search in different orders.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_plutonium_manifest.hpp"
#include "infrastructure/dbuct_pns_plutonium_runtime.hpp"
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

struct DbuctPnsPlutoniumManifestIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 64;
    static constexpr uint32_t k_seed = 42;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 4096;
    static constexpr size_t k_unreached_memory_budget = size_t(1) << 40;
    static constexpr size_t k_one_byte_memory_budget = 1;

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

    dbuct_pns_uranium_runtime make_uranium(uint32_t initial_var_count, size_t budget, uint32_t seed) {
        return dbuct_pns_uranium_runtime{database, initial_goals, initial_var_count, budget, seed,
                                         k_exploration_constant, k_grant_k};
    }

    dbuct_pns_plutonium_runtime make_plutonium(uint32_t initial_var_count, size_t budget, uint32_t seed,
                                               size_t memory_budget) {
        return dbuct_pns_plutonium_runtime{database, initial_goals, initial_var_count, budget, seed,
                                           k_exploration_constant, k_grant_k, memory_budget, cache_directory};
    }

    // Runs Uranium, then Plutonium, and expects Plutonium to report each of Uranium's solutions once, nothing else,
    // and to end the same way. Returns what Plutonium trimmed.
    dbuct_pns_trim_totals expect_uranium_solutions(uint32_t var_count, size_t budget, uint32_t seed,
                                                   size_t memory_budget) {
        dbuct_pns_uranium_runtime uranium = make_uranium(var_count, budget, seed);
        dbuct_pns_plutonium_runtime plutonium = make_plutonium(var_count, budget, seed, memory_budget);
        const solve_record expected = run(uranium, var_count, k_tick_cap);
        const solve_record got = run(plutonium, var_count, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), as_set(expected.solutions)) << "seed " << seed;
        EXPECT_EQ(got.solutions.size(), as_set(got.solutions).size()) << "seed " << seed;
        EXPECT_EQ(got.refuted, expected.refuted) << "seed " << seed;
        return plutonium.trim_totals();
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

    void push_forced_resolution_problem() {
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
    }

    void push_naturals() {
        const expr* x = pool.make_var(0);
        database.push(rule{fun("nat", {fun("s", {x})}), {fun("nat", {x})}, 0});
        database.push(rule{fun("nat", {atom("z")}), {}, 0});
        initial_goals.push(fun("nat", {pool.make_var(0)}));
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    std::string cache_directory = std::filesystem::temp_directory_path().string();
    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    expr_pool pool;
};

}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, WiringConstructsWithAnEmptyProblem) {
    EXPECT_NO_THROW((dbuct_pns_plutonium_manifest{database, initial_goals, 0, k_budget, k_seed,
                                                  k_exploration_constant, k_grant_k, k_unreached_memory_budget,
                                                  cache_directory}));
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, NothingIsTrimmedBeforeASearchStarts) {
    dbuct_pns_plutonium_runtime plutonium = make_plutonium(0, k_budget, k_seed, k_unreached_memory_budget);
    EXPECT_EQ(plutonium.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0}));
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, AColouringYieldsUraniumsModelsEachOnceWhileTrimming) {
    push_prism_colouring();
    for (uint32_t seed = 0; seed < 8; ++seed) {
        const dbuct_pns_trim_totals totals = expect_uranium_solutions(6, k_budget, seed, k_unreached_memory_budget);
        EXPECT_GT(totals.nogoods, 0u) << "seed " << seed;
        EXPECT_GT(totals.path_nodes, 0u) << "seed " << seed;
        EXPECT_GT(totals.tree_nodes, 0u) << "seed " << seed;
    }
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, AColouringPagedOutAfterEveryEpisodeYieldsUraniumsModelsEachOnce) {
    push_prism_colouring();
    for (uint32_t seed = 0; seed < 8; ++seed)
        expect_uranium_solutions(6, k_budget, seed, k_one_byte_memory_budget);
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, AColouringUnderASmallBudgetYieldsUraniumsModelsEachOnce) {
    push_prism_colouring();
    for (uint32_t seed = 0; seed < 8; ++seed)
        expect_uranium_solutions(6, 3, seed, k_unreached_memory_budget);
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, AForcedResolutionProblemYieldsItsOnlySolutionThenIsRefuted) {
    push_forced_resolution_problem();
    for (uint32_t seed = 0; seed < 8; ++seed) {
        dbuct_pns_plutonium_runtime plutonium = make_plutonium(1, k_budget, seed, k_one_byte_memory_budget);
        const solve_record got = run(plutonium, 1, k_tick_cap);
        EXPECT_EQ(got.solutions, (std::vector<solution>{{atom("b")}})) << "seed " << seed;
        EXPECT_TRUE(got.refuted) << "seed " << seed;
    }
}

TEST_F(DbuctPnsPlutoniumManifestIntegrationTest, PagingNeverRefutesAnInfiniteSearch) {
    push_naturals();
    dbuct_pns_plutonium_runtime plutonium = make_plutonium(1, 4, k_seed, k_one_byte_memory_budget);
    const solve_record got = run(plutonium, 1, k_tick_cap);
    EXPECT_FALSE(got.refuted);
    EXPECT_GE(as_set(got.solutions).size(), 3u);
    EXPECT_EQ(as_set(got.solutions).size(), got.solutions.size()) << "each model is reported once";
}
