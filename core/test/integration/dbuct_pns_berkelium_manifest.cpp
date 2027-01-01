// Integration: dbuct_pns_berkelium_manifest, the prefix-nogood solver with guides, wired from real components.
//
// The contract checked here: guides decide only which goal comes next, so any guides leave the answers unchanged; they
// match goals under the live bindings; the goal they name is the one that is resolved; and a guard decides whether a
// guide applies, by looking at the live bindings without changing them.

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
#include "infrastructure/function_store.hpp"
#include "infrastructure/functor_names.hpp"
#include "infrastructure/guide_store.hpp"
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
    // The goal the guides and the heuristic name is always the one taken, never a goal picked at random.
    static constexpr double k_always_usual = 1.0;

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
        return make_berkelium_picking(initial_var_count, seed,
                                      dbuct_pns_berkelium_runtime::k_default_usual_goal_probability);
    }

    dbuct_pns_berkelium_runtime make_berkelium_picking(uint32_t initial_var_count, uint32_t seed,
                                                       double usual_goal_probability) {
        return dbuct_pns_berkelium_runtime{
            database, initial_goals, initial_var_count, k_budget, seed, k_exploration_constant, k_grant_k,
            usual_goal_probability, guides_in_order, functions};
    }

    void push_small() {
        database.push(rule{fun("eq", {var(0), var(0)}), {}, 0});
        database.push(rule{fun("small", {var(0)}), {fun("lt", {var(0), peano(3)})}, 0});
        database.push(rule{fun("small", {var(0)}), {fun("eq", {var(0), peano(0)})}, 0});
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

    const expr* is_variable(const expr* asked) {
        return pool.make_functor(k_is_variable_functor_id, {asked});
    }

    const expr* negation(const expr* negated) {
        return pool.make_functor(k_not_functor_id, {negated});
    }

    // known(T) | !?T.
    // number(z).
    // number(T) | !?T => T =.. [s, N], number(N).
    // Without the !?T an unbound T would be built into s(N) with N unbound, and so on without end.
    void push_functions() {
        functions.push({.head = fun("known", {var(0)}), .guard = {negation(is_variable(var(0)))}, .body = {},
                        .var_count = 1});
        functions.push({.head = fun("number", {fun("z", {})}), .guard = {}, .body = {}, .var_count = 0});
        const expr* name_and_argument = pool.make_functor(
            k_cons_functor_id,
            {fun("s", {}), pool.make_functor(k_cons_functor_id, {var(1), pool.make_functor(k_nil_functor_id, {})})});
        functions.push({.head = fun("number", {var(0)}),
                        .guard = {negation(is_variable(var(0)))},
                        .body = {pool.make_functor(k_decompose_functor_id, {var(0), name_and_argument}),
                                 fun("number", {var(1)})},
                        .var_count = 2});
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

    // nat, add, lt and mul over z and s, as in cli/examples/arithmetic/db.chc.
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

    // Each seed must find that many models and then run out, within the ticks allowed.
    void expect_models_then_refutation(uint32_t var_count, size_t model_count, size_t max_ticks) {
        for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
            dbuct_pns_berkelium_runtime berkelium = make_berkelium(var_count, seed);
            const solve_record got = run(berkelium, var_count, max_ticks);
            EXPECT_TRUE(got.refuted) << "seed " << seed;
            EXPECT_EQ(got.solutions.size(), model_count) << "seed " << seed;
        }
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    guide_store guides_in_order;
    function_store functions;
    expr_pool pool;
};

}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, WithoutGuidesTheAnswersAreGalliums) {
    push_two_sums();
    expect_galliums_answers(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, GuidesForKnownNumbersLeaveTheAnswersUnchanged) {
    push_two_sums();
    guides_in_order.push({.goal = fun("add", {fun("s", {var(0)}), var(1), var(2)}), .companions = {}, .guard = {},
                          .var_count = 3});
    guides_in_order.push({.goal = fun("add", {var(0), var(1), fun("s", {var(2)})}), .companions = {}, .guard = {},
                          .var_count = 3});
    expect_galliums_answers(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, GuidesWithCompanionsAndSharedVariablesLeaveTheAnswersUnchanged) {
    push_two_sums();
    guides_in_order.push({.goal = fun("add", {var(0), var(1), var(2)}),
                          .companions = {fun("add", {var(1), var(3), fun("s", {var(4)})})},
                          .guard = {}, .var_count = 5});
    guides_in_order.push({.goal = fun("add", {var(0), var(0), var(1)}), .companions = {}, .guard = {}, .var_count = 2});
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
        guide_store one_guide;
        one_guide.push({.goal = fun(named, {var(0)}), .companions = {}, .guard = {}, .var_count = 1});
        dbuct_pns_berkelium_runtime berkelium{two_goals, goals, 1, k_budget, 1, k_exploration_constant, k_grant_k,
                                              k_always_usual, one_guide, functions};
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

// Guards that call functions, take numbers apart and fail on unknown ones are evaluated all through the search, at
// every depth and under every binding it makes.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, GuardsLeaveTheAnswersUnchanged) {
    push_two_sums();
    push_functions();
    guides_in_order.push({.goal = fun("add", {var(0), var(1), var(2)}),
                          .companions = {},
                          .guard = {fun("number", {var(2)}), is_variable(var(0))},
                          .var_count = 3});
    guides_in_order.push({.goal = fun("add", {var(0), var(1), var(2)}),
                          .companions = {fun("add", {var(1), var(3), var(4)})},
                          .guard = {fun("known", {var(4)}),
                                    negation(fun("number", {var(1)}))},
                          .var_count = 5});
    guides_in_order.push({.goal = var(0), .companions = {}, .guard = {fun("nobody_wrote_this", {var(0)})},
                          .var_count = 1});
    expect_galliums_answers(3);
}

// first(X) and second(X) both hold for 0 and 1, and whichever goes first is the one decided. The guide for first comes
// first, so first is decided unless its guard keeps the guide from applying.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuardDecidesWhetherItsGuideApplies) {
    push_functions();
    struct guarded_case {
        std::vector<const expr*> guard;
        subgoal_id decided;
    };
    const std::vector<guarded_case> cases{
        {.guard = {is_variable(var(0))}, .decided = 0},
        {.guard = {negation(fun("known", {var(0)}))}, .decided = 0},
        {.guard = {fun("known", {var(0)})}, .decided = 1},
        {.guard = {fun("number", {var(0)})}, .decided = 1},
        {.guard = {is_variable(var(0)), fun("nobody_wrote_this", {})}, .decided = 1},
    };
    for (size_t index = 0; index < cases.size(); ++index) {
        db two_goals;
        for (const char* name : {"first", "second"}) {
            for (size_t value = 0; value < 2; ++value)
                two_goals.push(rule{fun(name, {peano(value)}), {}, 0});
        }
        initial_goal_exprs goals;
        goals.push(fun("first", {var(0)}));
        goals.push(fun("second", {var(0)}));
        guide_store two_guides;
        two_guides.push({.goal = fun("first", {var(0)}), .companions = {}, .guard = cases[index].guard,
                         .var_count = 1});
        two_guides.push({.goal = fun("second", {var(0)}), .companions = {}, .guard = {}, .var_count = 1});
        dbuct_pns_berkelium_runtime berkelium{two_goals, goals, 1, k_budget, 1, k_exploration_constant, k_grant_k,
                                              k_always_usual, two_guides, functions};
        size_t decision_count = 0;
        while (berkelium.next()) {
            if (!berkelium.solved())
                continue;
            const lemma decisions = berkelium.derive_decision_lemma();
            for (const resolution_lineage* decision : decisions.get_resolutions()) {
                EXPECT_EQ(decision->parent->idx, cases[index].decided) << "case " << index;
                ++decision_count;
            }
        }
        EXPECT_GT(decision_count, 0) << "case " << index;
    }
}

// first(X) & tag(T, _) | T =.. [name]. takes first before second, and second(_). comes after it. Two tags are waiting,
// a and b, each until X is known. Whichever of them the companion is matched with first, the guard holds for only one
// of the two names, so for one of them it must fail and the other tag must be tried. No tag is named c, so then first
// is not taken first.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AnotherGoalIsTriedForACompanionWhenTheGuardDoesNotHold) {
    struct named_case {
        const char* name;
        subgoal_id decided;
    };
    const std::vector<named_case> cases{{.name = "a", .decided = 0}, {.name = "b", .decided = 0},
                                        {.name = "c", .decided = 1}};
    for (const named_case& tried : cases) {
        db tagged;
        for (const char* name : {"first", "second"}) {
            for (size_t value = 0; value < 2; ++value)
                tagged.push(rule{fun(name, {peano(value)}), {}, 0});
        }
        for (const char* name : {"a", "b"}) {
            for (size_t value = 0; value < 2; ++value)
                tagged.push(rule{fun("tag", {fun(name, {}), peano(value)}), {}, 0});
        }
        initial_goal_exprs goals;
        goals.push(fun("first", {var(0)}));
        goals.push(fun("second", {var(0)}));
        goals.push(fun("tag", {fun("a", {}), var(0)}));
        goals.push(fun("tag", {fun("b", {}), var(0)}));
        const expr* only_the_name = pool.make_functor(
            k_cons_functor_id, {fun(tried.name, {}), pool.make_functor(k_nil_functor_id, {})});
        guide_store tagged_guides;
        tagged_guides.push({.goal = fun("first", {var(0)}),
                            .companions = {fun("tag", {var(1), var(2)})},
                            .guard = {pool.make_functor(k_decompose_functor_id, {var(1), only_the_name})},
                            .var_count = 3});
        tagged_guides.push({.goal = fun("second", {var(0)}), .companions = {}, .guard = {}, .var_count = 1});
        dbuct_pns_berkelium_runtime berkelium{tagged, goals, 1, k_budget, 1, k_exploration_constant, k_grant_k,
                                              k_always_usual, tagged_guides, functions};
        size_t decision_count = 0;
        while (berkelium.next()) {
            if (!berkelium.solved())
                continue;
            const lemma decisions = berkelium.derive_decision_lemma();
            for (const resolution_lineage* decision : decisions.get_resolutions()) {
                EXPECT_EQ(decision->parent->idx, tried.decided) << "name " << tried.name;
                ++decision_count;
            }
        }
        EXPECT_GT(decision_count, 0) << "name " << tried.name;
    }
}

// The endless recursion is always the goal the guide names. The tree still gives the other rule its turn.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatFollowsAnEndlessGoalHidesNoSolution) {
    push_naturals();
    initial_goals.push(fun("nat", {var(1)}));
    guides_in_order.push({.goal = fun("nat", {var(0)}), .companions = {fun("nat", {var(1)})}, .guard = {},
                          .var_count = 2});
    dbuct_pns_berkelium_runtime berkelium = make_berkelium(2, 1);
    const solve_record got = run(berkelium, 2, 400);
    EXPECT_FALSE(got.refuted);
    const std::set<solution> found(got.solutions.begin(), got.solutions.end());
    for (size_t left = 0; left < 3; ++left) {
        for (size_t right = 0; right < 3; ++right)
            EXPECT_TRUE(found.contains({peano(left), peano(right)})) << left << ", " << right;
    }
}

// mul(A, 0, 2) fits one rule only, and resolving it gives mul(A1, 0, 2) with A one larger: a chain of forced goals
// without end. lt(A, 3) is forced too once A is an s, and it is what ends the chain. Forced goals are taken oldest
// first, so it gets its turn.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AnEndlessChainOfForcedGoalsIsEndedByAForcedGoalThatWaited) {
    push_arithmetic();
    initial_goals.push(fun("lt", {var(0), peano(3)}));
    initial_goals.push(fun("mul", {var(0), peano(0), peano(2)}));
    expect_models_then_refutation(1, 0, 200);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheForcedGoalThatEndsAChainMayComeAfterItInTheGoals) {
    push_arithmetic();
    initial_goals.push(fun("mul", {var(0), peano(0), peano(2)}));
    initial_goals.push(fun("lt", {var(0), peano(3)}));
    expect_models_then_refutation(1, 0, 200);
}

// The guide has the bound of either number taken first, so the second number may be picked as zero before the first
// is bounded. That used to start the endless chain above.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatTakesEitherBoundFirstStillLetsTheSearchRunOut) {
    push_arithmetic();
    initial_goals.push(fun("lt", {var(0), peano(4)}));
    initial_goals.push(fun("lt", {var(1), peano(4)}));
    initial_goals.push(fun("mul", {var(0), var(1), peano(2)}));
    guides_in_order.push({.goal = fun("lt", {var(0), var(1)}), .companions = {}, .guard = {}, .var_count = 2});
    expect_models_then_refutation(2, 2, 2000);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, FactorsAreFoundAndTheSearchRunsOutWithoutAGuide) {
    push_arithmetic();
    initial_goals.push(fun("lt", {var(0), peano(5)}));
    initial_goals.push(fun("lt", {var(1), peano(5)}));
    initial_goals.push(fun("mul", {var(0), var(1), peano(4)}));
    expect_models_then_refutation(2, 3, 2000);
}

// Picking B as zero leaves mul(A, 0, 2), which fits one rule only and gives itself again with A one larger: a chain
// of forced goals without end, which small(A) cannot stop, since two rules fit it and it is never forced. No model
// is down there. The one model, A = 2 and B = 1, is down the other pick of B, and it is still found.
//
// The search is not asked to run out here: it is meant to find every model, not to refute every goal without one.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AnEndlessChainOfForcedGoalsHidesNoModel) {
    push_arithmetic();
    push_small();
    initial_goals.push(fun("lt", {var(1), peano(2)}));
    initial_goals.push(fun("small", {var(0)}));
    initial_goals.push(fun("mul", {var(0), var(1), peano(2)}));
    for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
        dbuct_pns_berkelium_runtime berkelium = make_berkelium(2, seed);
        const solve_record got = run(berkelium, 2, 60);
        const std::set<solution> found(got.solutions.begin(), got.solutions.end());
        EXPECT_TRUE(found.contains({peano(2), peano(1)})) << "seed " << seed;
        EXPECT_EQ(got.solutions.size(), 1) << "seed " << seed;
    }
}

// small(A) bounds A, but two rules fit it whatever A is, so it is never a forced goal, and mul(A, 0, 2) is an endless
// chain of forced goals. Now and then a goal is picked at random in place of the forced one, so small(A) gets its
// turn and the search runs out.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGoalPickedAtRandomEndsAnEndlessChainOfForcedGoals) {
    push_arithmetic();
    push_small();
    initial_goals.push(fun("small", {var(0)}));
    initial_goals.push(fun("mul", {var(0), peano(0), peano(2)}));
    expect_models_then_refutation(1, 0, 2000);
}

// The same search with no goal ever picked at random: the forced chain is followed every time.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, WithNoGoalPickedAtRandomAnEndlessChainOfForcedGoalsGoesOn) {
    push_arithmetic();
    push_small();
    initial_goals.push(fun("small", {var(0)}));
    initial_goals.push(fun("mul", {var(0), peano(0), peano(2)}));
    dbuct_pns_berkelium_runtime berkelium = make_berkelium_picking(1, 0, k_always_usual);
    const solve_record got = run(berkelium, 1, 200);
    EXPECT_FALSE(got.refuted);
    EXPECT_TRUE(got.solutions.empty());
}

// big(A), small(A) has no model. The guide always names nat(A), which gives itself again without end. A goal picked
// at random in place of the guide's lets big and small be taken, and the search runs out.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGoalPickedAtRandomEndsAGuidesEndlessGoal) {
    push_arithmetic();
    push_small();
    database.push(rule{fun("big", {var(0)}), {fun("lt", {peano(3), var(0)})}, 0});
    database.push(rule{fun("big", {var(0)}), {fun("eq", {var(0), peano(5)})}, 0});
    initial_goals.push(fun("nat", {var(0)}));
    initial_goals.push(fun("big", {var(0)}));
    initial_goals.push(fun("small", {var(0)}));
    guides_in_order.push({.goal = fun("nat", {var(0)}), .companions = {}, .guard = {}, .var_count = 1});
    expect_models_then_refutation(1, 0, 2000);
}
