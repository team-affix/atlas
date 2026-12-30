// Integration: dbuct_pns_berkelium_manifest, the prefix-nogood solver with guides, wired from real components.
//
// The contract checked here: guides decide only which goal comes next, so any guides leave the answers unchanged; they
// match goals under the live bindings; and the goal they name is the one that is resolved.

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_berkelium_manifest.hpp"
#include "infrastructure/dbuct_pns_berkelium_runtime.hpp"
#include "infrastructure/dbuct_pns_gallium_runtime.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/guides.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"

namespace {

using solution = std::vector<const expr*>;

struct solve_record {
    std::vector<solution> solutions;
    bool refuted;
};

struct DbuctPnsBerkeliumManifestIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 64;
    static constexpr uint32_t k_seed_count = 8;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 20000;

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

    dbuct_pns_berkelium_runtime make_berkelium(uint32_t initial_var_count, uint32_t seed) {
        return dbuct_pns_berkelium_runtime{
            database, initial_goals, initial_var_count, k_budget, seed, k_exploration_constant, k_grant_k,
            guides_in_order};
    }

    // Under several seeds, the guides leave Gallium's answers unchanged: each found once, and then a refutation.
    void expect_galliums_answers(uint32_t var_count) {
        for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
            dbuct_pns_gallium_runtime gallium{database, initial_goals, var_count, k_budget, seed,
                                              k_exploration_constant, k_grant_k};
            const solve_record expected = run(gallium, var_count, k_tick_cap);
            ASSERT_TRUE(expected.refuted);
            dbuct_pns_berkelium_runtime berkelium = make_berkelium(var_count, seed);
            const solve_record got = run(berkelium, var_count, k_tick_cap);
            EXPECT_TRUE(got.refuted) << "seed " << seed;
            EXPECT_EQ(std::multiset<solution>(got.solutions.begin(), got.solutions.end()),
                      std::multiset<solution>(expected.solutions.begin(), expected.solutions.end()))
                << "seed " << seed;
        }
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const expr* var(uint32_t index) {
        return pool.make_var(index);
    }

    const expr* peano(size_t value) {
        const expr* number = fun("z", {});
        for (size_t step = 0; step < value; ++step)
            number = fun("s", {number});
        return number;
    }

    // add(X, Y, 6), add(Y, Z, 4): five models.
    void push_two_sums() {
        database.push(rule{fun("add", {peano(0), var(0), var(0)}), {}, 0});
        database.push(rule{fun("add", {fun("s", {var(0)}), var(1), fun("s", {var(2)})}),
                           {fun("add", {var(0), var(1), var(2)})}, 0});
        initial_goals.push(fun("add", {var(0), var(1), peano(6)}));
        initial_goals.push(fun("add", {var(1), var(2), peano(4)}));
    }

    // nat(X), which has endlessly many models.
    void push_naturals() {
        database.push(rule{fun("nat", {peano(0)}), {}, 0});
        database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
        initial_goals.push(fun("nat", {var(0)}));
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    guides guides_in_order;
    expr_pool pool;
};

}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, WithoutGuidesTheAnswersAreGalliums) {
    push_two_sums();
    expect_galliums_answers(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, GuidesForKnownNumbersLeaveTheAnswersUnchanged) {
    push_two_sums();
    guides_in_order.push({.goal = fun("add", {fun("s", {var(0)}), var(1), var(2)}), .companions = {}, .var_count = 3});
    guides_in_order.push({.goal = fun("add", {var(0), var(1), fun("s", {var(2)})}), .companions = {}, .var_count = 3});
    expect_galliums_answers(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, GuidesWithCompanionsAndSharedVariablesLeaveTheAnswersUnchanged) {
    push_two_sums();
    guides_in_order.push({.goal = fun("add", {var(0), var(1), var(2)}),
                          .companions = {fun("add", {var(1), var(3), fun("s", {var(4)})})},
                          .var_count = 5});
    guides_in_order.push({.goal = fun("add", {var(0), var(0), var(1)}), .companions = {}, .var_count = 2});
    expect_galliums_answers(3);
}

// first(X) and second(X) both hold for 0 and 1. Whichever goal goes first is decided, and the other then has one rule
// left and is not. So the goal decided in a solution is the one the guide named.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheGoalAGuideNamesIsTheOneDecided) {
    for (const char* named : {"first", "second"}) {
        db two_goals;
        for (const char* name : {"first", "second"}) {
            for (size_t value = 0; value < 2; ++value)
                two_goals.push(rule{fun(name, {peano(value)}), {}, 0});
        }
        initial_goal_exprs goals;
        goals.push(fun("first", {var(0)}));
        goals.push(fun("second", {var(0)}));
        guides one_guide;
        one_guide.push({.goal = fun(named, {var(0)}), .companions = {}, .var_count = 1});
        dbuct_pns_berkelium_runtime berkelium{two_goals, goals, 1, k_budget, 1, k_exploration_constant, k_grant_k,
                                              one_guide};
        size_t decision_count = 0;
        while (berkelium.next()) {
            if (!berkelium.solved())
                continue;
            const lemma decisions = berkelium.derive_decision_lemma();
            for (const resolution_lineage* decision : decisions.get_resolutions()) {
                EXPECT_EQ(decision->parent->idx, std::string(named) == "first" ? 0 : 1) << named;
                ++decision_count;
            }
        }
        EXPECT_GT(decision_count, 0) << named;
    }
}

// The endless recursion is always the goal the guide names. The tree still gives the other rule its turn.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatFollowsAnEndlessGoalHidesNoSolution) {
    push_naturals();
    initial_goals.push(fun("nat", {var(1)}));
    guides_in_order.push({.goal = fun("nat", {var(0)}), .companions = {fun("nat", {var(1)})}, .var_count = 2});
    dbuct_pns_berkelium_runtime berkelium = make_berkelium(2, 1);
    const solve_record got = run(berkelium, 2, 400);
    EXPECT_FALSE(got.refuted);
    const std::set<solution> found(got.solutions.begin(), got.solutions.end());
    for (size_t left = 0; left < 3; ++left) {
        for (size_t right = 0; right < 3; ++right)
            EXPECT_TRUE(found.contains({peano(left), peano(right)})) << left << ", " << right;
    }
}
