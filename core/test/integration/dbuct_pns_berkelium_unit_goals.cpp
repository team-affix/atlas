// Integration: Berkelium's whole search over its unit goal age index, over many seeds and weightings.
//
// The contract checked here: whichever goals are resolved as unit goals, as turns, or from a stored choice, and in
// whatever order the weights have them taken, every model is found exactly once and the search then runs out.

#include <cstddef>
#include <cstdint>
#include <set>
#include <tuple>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_berkelium_runtime.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/function_store.hpp"
#include "infrastructure/guide_store.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_goal_chooser_weights.hpp"
#include "functor_fixture.hpp"

namespace {

using solution = std::vector<const expr*>;

// The ways the goal to resolve next is weighted: the usual weights; a unit goal always first; unit goals and random
// goals evenly; and unit goals only as a last resort.
constexpr pns_goal_chooser_weights k_weightings[4]{
    dbuct_pns_berkelium_runtime::k_default_goal_chooser_weights,
    {.unit = 1, .guided = 0, .heuristic = 0, .random = 0},
    {.unit = 1, .guided = 0, .heuristic = 0, .random = 1},
    {.unit = 0, .guided = 0, .heuristic = 1, .random = 1}};

struct DbuctPnsBerkeliumUnitGoalsIntegrationTest
    : public ::testing::TestWithParam<std::tuple<uint32_t, size_t, size_t>> {
    static constexpr size_t k_budget = 64;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 20000;

    template<typename Runtime>
    std::multiset<solution> solve(Runtime& runtime, uint32_t var_count, bool& refuted) {
        std::multiset<solution> found;
        refuted = false;
        for (size_t tick = 0; tick < k_tick_cap; ++tick) {
            if (!runtime.next()) {
                refuted = true;
                return found;
            }
            if (!runtime.solved())
                continue;
            solution model;
            for (uint32_t var = 0; var < var_count; ++var)
                model.push_back(pool.import(runtime.normalize({pool.make_var(var), 0})));
            found.insert(model);
        }
        return found;
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const expr* var(uint32_t index) { return pool.make_var(index); }

    const expr* peano(size_t value) {
        const expr* number = fun("z", {});
        for (size_t step = 0; step < value; ++step)
            number = fun("s", {number});
        return number;
    }

    void push_arithmetic() {
        database.push(rule{fun("nat", {peano(0)}), {}, 0});
        database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
        database.push(rule{fun("add", {peano(0), var(0), var(0)}), {}, 0});
        database.push(rule{fun("add", {fun("s", {var(0)}), var(1), fun("s", {var(2)})}),
                           {fun("add", {var(0), var(1), var(2)})}, 0});
        database.push(rule{fun("lt", {peano(0), fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
        database.push(rule{fun("lt", {fun("s", {var(0)}), fun("s", {var(1)})}), {fun("lt", {var(0), var(1)})}, 0});
        database.push(rule{fun("mul", {peano(0), var(0), peano(0)}), {fun("nat", {var(0)})}, 0});
        database.push(rule{fun("mul", {fun("s", {var(0)}), var(1), var(2)}),
                           {fun("mul", {var(0), var(1), var(3)}), fun("add", {var(3), var(1), var(2)})}, 0});
    }

    solution numbers(std::vector<size_t> values) {
        solution model;
        for (const size_t value : values)
            model.push_back(peano(value));
        return model;
    }

    // Pushes the goals of one problem and gives its models, one number for each variable of the goals.
    std::multiset<solution> push_problem(size_t problem) {
        push_arithmetic();
        if (problem == 0) {   // two sums that share a number
            initial_goals.push(fun("add", {var(0), var(1), peano(6)}));
            initial_goals.push(fun("add", {var(1), var(2), peano(4)}));
            return {numbers({6, 0, 4}), numbers({5, 1, 3}), numbers({4, 2, 2}), numbers({3, 3, 1}),
                    numbers({2, 4, 0})};
        }
        if (problem == 1) {   // the factors of four below five
            initial_goals.push(fun("lt", {var(0), peano(5)}));
            initial_goals.push(fun("lt", {var(1), peano(5)}));
            initial_goals.push(fun("mul", {var(0), var(1), peano(4)}));
            return {numbers({1, 4}), numbers({2, 2}), numbers({4, 1})};
        }
        if (problem == 2) {   // a chain of sums, every step a unit goal
            initial_goals.push(fun("add", {peano(3), peano(2), var(0)}));
            initial_goals.push(fun("add", {var(0), peano(1), var(1)}));
            initial_goals.push(fun("lt", {var(1), peano(8)}));
            return {numbers({5, 6})};
        }
        if (problem == 3) {   // a number below three that is also above one
            initial_goals.push(fun("lt", {var(0), peano(3)}));
            initial_goals.push(fun("lt", {peano(1), var(0)}));
            return {numbers({2})};
        }
        initial_goals.push(fun("lt", {var(0), peano(3)}));   // no number is below three and times zero two
        initial_goals.push(fun("mul", {var(0), peano(0), peano(2)}));
        return {};
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    guide_store guides_in_order;
    function_store functions;
    expr_pool pool;
};

}

TEST_P(DbuctPnsBerkeliumUnitGoalsIntegrationTest, EveryModelIsFoundOnceAndTheSearchRunsOut) {
    const uint32_t seed = std::get<0>(GetParam());
    const std::multiset<solution> expected = push_problem(std::get<1>(GetParam()));
    const uint32_t var_count = expected.empty() ? 1 : static_cast<uint32_t>(expected.begin()->size());
    const pns_goal_chooser_weights weights = k_weightings[std::get<2>(GetParam())];
    bool refuted = false;
    dbuct_pns_berkelium_runtime berkelium{database, initial_goals, var_count, k_budget, seed, k_exploration_constant,
                                          k_grant_k, weights, guides_in_order, functions};
    const std::multiset<solution> got = solve(berkelium, var_count, refuted);
    EXPECT_TRUE(refuted);
    EXPECT_EQ(got, expected);
}

INSTANTIATE_TEST_SUITE_P(SeedsProblemsAndWeightings, DbuctPnsBerkeliumUnitGoalsIntegrationTest,
                         ::testing::Combine(::testing::Range(uint32_t{0}, uint32_t{10}),
                                            ::testing::Range(size_t{0}, size_t{5}),
                                            ::testing::Range(size_t{0}, size_t{4})));
