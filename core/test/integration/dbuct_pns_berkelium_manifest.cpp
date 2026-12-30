// Integration: dbuct_pns_berkelium_manifest, the prefix-nogood solver with a guide, wired from real components.
//
// The contract checked here: a guide decides only the order of the search, so any guide leaves the answers unchanged;
// it is asked about a goal only where none was chosen before; and what it reads through its view is the live state.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_berkelium_manifest.hpp"
#include "infrastructure/dbuct_pns_berkelium_runtime.hpp"
#include "infrastructure/dbuct_pns_gallium_runtime.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/guide_definition_maker.hpp"
#include "infrastructure/guide_loader.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/silent_guide.hpp"
#include "infrastructure/term_pattern_matcher.hpp"
#include "value_objects/expr.hpp"
#include "functor_fixture.hpp"
#include "unruly_guide.hpp"

namespace {

using solution = std::vector<const expr*>;

struct solve_record {
    std::vector<solution> solutions;
    bool refuted;
};

// What the guides below were asked, over the current test.
struct question_log {
    std::vector<const goal_lineage*> goals_asked_for_candidates;
    std::set<std::string> goal_names;
    size_t goal_questions;
    size_t guides_made;
};

question_log questions;

// Leaves every choice to the solver, but writes down what it is asked.
struct listening_guide {
    listening_guide() { ++questions.guides_made; }

    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view) {
        ++questions.goal_questions;
        for (const goal_lineage* gl : view.list_active_goals(view.maker))
            record_name(view, gl);
        return std::nullopt;
    }

    std::optional<rule_id> try_choose_candidate(const solver_view& view, const goal_lineage* gl,
                                                const std::vector<rule_id>& candidates) {
        questions.goals_asked_for_candidates.push_back(gl);
        const std::vector<rule_id> listed = view.list_candidates(view.maker, gl);
        EXPECT_EQ(std::set<rule_id>(listed.begin(), listed.end()),
                  std::set<rule_id>(candidates.begin(), candidates.end()));
        const expr::functor& goal = std::get<expr::functor>(view.get_goal_expr(view.maker, gl).skeleton->content);
        for (const rule_id candidate : candidates)
            EXPECT_EQ(std::get<expr::functor>(view.get_rule(view.maker, candidate)->head->content).id, goal.id);
        return std::nullopt;
    }

    void record_name(const solver_view& view, const goal_lineage* gl) {
        const framed_expr goal = view.get_goal_expr(view.maker, gl);
        questions.goal_names.insert(
            view.get_functor_name(view.maker, std::get<expr::functor>(goal.skeleton->content).id));
    }
};

// Always takes the candidate with the highest id, and leaves goals to the solver.
struct last_candidate_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view&) { return std::nullopt; }
    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*,
                                                const std::vector<rule_id>& candidates) {
        return *std::max_element(candidates.begin(), candidates.end());
    }
};

// Takes check(X) only once X is bound, which it can only see through live bindings.
struct bound_check_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view) {
        const term_pattern any{.functor_name = std::nullopt, .args = {}};
        const term_pattern check{.functor_name = "check", .args = {any}};
        const term_pattern check_z{.functor_name = "check", .args = {{.functor_name = "z", .args = {}}}};
        const term_pattern check_s{.functor_name = "check", .args = {{.functor_name = "s", .args = {any}}}};
        for (const goal_lineage* gl : view.list_active_goals(view.maker)) {
            const framed_expr goal = view.get_goal_expr(view.maker, gl);
            const bool bound = matcher.matches(view, goal, check_z) || matcher.matches(view, goal, check_s);
            if (bound || !matcher.matches(view, goal, check))
                return gl;
        }
        ADD_FAILURE() << "check was left alone without its argument bound";
        return std::nullopt;
    }
    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*, const std::vector<rule_id>&) {
        return std::nullopt;
    }
    term_pattern_matcher<solver_view> matcher;
};

struct wrong_goal_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view&) { return &made_up; }
    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*, const std::vector<rule_id>&) {
        return std::nullopt;
    }
    goal_lineage made_up{.parent = nullptr, .idx = 99};
};

struct wrong_candidate_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view&) { return std::nullopt; }
    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*, const std::vector<rule_id>&) {
        return 9999;
    }
};

struct DbuctPnsBerkeliumManifestIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 64;
    static constexpr uint32_t k_seed_count = 8;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 20000;

    DbuctPnsBerkeliumManifestIntegrationTest() { questions = question_log{}; }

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

    template<typename Guide>
    dbuct_pns_berkelium_runtime make_berkelium(uint32_t initial_var_count, uint32_t seed) {
        return dbuct_pns_berkelium_runtime{
            database, initial_goals, initial_var_count, k_budget, seed, k_exploration_constant, k_grant_k,
            functors.names, guide_definition_maker<Guide>{}.make()};
    }

    // Under several seeds, the guide leaves Gallium's answers unchanged: each found once, and then a refutation.
    template<typename Guide>
    void expect_galliums_answers(uint32_t var_count) {
        for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
            dbuct_pns_gallium_runtime gallium{database, initial_goals, var_count, k_budget, seed,
                                              k_exploration_constant, k_grant_k};
            const solve_record expected = run(gallium, var_count, k_tick_cap);
            ASSERT_TRUE(expected.refuted);
            dbuct_pns_berkelium_runtime berkelium = make_berkelium<Guide>(var_count, seed);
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

    // pick(X), check(X), with X in 0..5 and check holding for 1, 3 and 5.
    void push_pick_and_check() {
        for (size_t value = 0; value < 6; ++value)
            database.push(rule{fun("pick", {peano(value)}), {}, 0});
        for (size_t value = 1; value < 6; value += 2)
            database.push(rule{fun("check", {peano(value)}), {}, 0});
        initial_goals.push(fun("pick", {var(0)}));
        initial_goals.push(fun("check", {var(0)}));
    }

    // nat(X), with the infinitely long proof first in line for a guide that takes the last candidate.
    void push_naturals() {
        database.push(rule{fun("nat", {peano(0)}), {}, 0});
        database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
        initial_goals.push(fun("nat", {var(0)}));
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    expr_pool pool;
};

}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, WithoutAGuideTheAnswersAreGalliums) {
    push_two_sums();
    expect_galliums_answers<silent_guide>(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatChoosesAtRandomLeavesTheAnswersUnchanged) {
    push_two_sums();
    expect_galliums_answers<unruly_guide>(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatAlwaysTakesTheSameCandidateLeavesTheAnswersUnchanged) {
    push_two_sums();
    expect_galliums_answers<last_candidate_guide>(3);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideLoadedFromALibraryLeavesTheAnswersUnchanged) {
    push_two_sums();
    guide_loader loader;
    dbuct_pns_berkelium_runtime berkelium{database, initial_goals, 3, k_budget, 1, k_exploration_constant, k_grant_k,
                                          functors.names, loader.load("build/test_guides/silent.so")};
    const solve_record got = run(berkelium, 3, k_tick_cap);
    EXPECT_TRUE(got.refuted);
    EXPECT_EQ(got.solutions.size(), 5);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheGuideReadsLiveBindingsWhenItChooses) {
    push_pick_and_check();
    expect_galliums_answers<bound_check_guide>(1);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheGuideSeesTheActiveGoalsByName) {
    push_pick_and_check();
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<listening_guide>(1, 1);
    EXPECT_TRUE(run(berkelium, 1, k_tick_cap).refuted);
    EXPECT_EQ(questions.goal_names, (std::set<std::string>{"pick", "check"}));
}

// listening_guide itself checks that the candidates it is offered are the goal's.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheGuideIsAskedForACandidateOfTheGoalChosenAtThePath) {
    push_two_sums();
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<listening_guide>(3, 1);
    EXPECT_TRUE(run(berkelium, 3, k_tick_cap).refuted);
    EXPECT_FALSE(questions.goals_asked_for_candidates.empty());
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, EachRunHasAGuideOfItsOwn) {
    push_two_sums();
    dbuct_pns_berkelium_runtime first = make_berkelium<listening_guide>(3, 1);
    dbuct_pns_berkelium_runtime second = make_berkelium<listening_guide>(3, 1);
    EXPECT_EQ(questions.guides_made, 2);
}

// With one goal and no unit goal, the only path where a goal is chosen by turn is the root: however many episodes pass
// through it, the guide is asked there once.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, TheGuideIsNotAskedAgainWhereAGoalWasAlreadyChosen) {
    for (size_t value = 0; value < 6; ++value)
        database.push(rule{fun("pick", {peano(value)}), {}, 0});
    initial_goals.push(fun("pick", {var(0)}));
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<listening_guide>(1, 1);
    const solve_record got = run(berkelium, 1, k_tick_cap);
    EXPECT_TRUE(got.refuted);
    EXPECT_EQ(got.solutions.size(), 6);
    EXPECT_EQ(questions.goal_questions, 1);
}

// The guide always takes the rule that never ends. The tree still offers the other one at every depth it reaches.
TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGuideThatOnlyFollowsAnEndlessBranchHidesNoSolution) {
    push_naturals();
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<last_candidate_guide>(1, 1);
    const solve_record got = run(berkelium, 1, 60);
    EXPECT_FALSE(got.refuted);
    const std::set<solution> found(got.solutions.begin(), got.solutions.end());
    for (size_t value = 0; value < 5; ++value)
        EXPECT_TRUE(found.contains({peano(value)})) << value;
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, AGoalThatIsNotActiveIsReported) {
    push_two_sums();
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<wrong_goal_guide>(3, 1);
    EXPECT_THROW(run(berkelium, 3, k_tick_cap), std::runtime_error);
}

TEST_F(DbuctPnsBerkeliumManifestIntegrationTest, ACandidateThatWasNotOfferedIsReported) {
    push_two_sums();
    dbuct_pns_berkelium_runtime berkelium = make_berkelium<wrong_candidate_guide>(3, 1);
    EXPECT_THROW(run(berkelium, 3, k_tick_cap), std::runtime_error);
}
