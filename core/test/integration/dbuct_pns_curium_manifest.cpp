// Integration: dbuct_pns_curium_manifest, the prefix-nogood solver with tabling, wired from real components.
//
// The contract checked here: with nothing tabled Curium is a plain prefix-nogood solver; whatever is tabled, it finds
// exactly the program's answers; and with recursion tabled it reports REFUTED once the answers run out, where a solver
// without tables would search forever.

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_curium_manifest.hpp"
#include "infrastructure/dbuct_pns_curium_runtime.hpp"
#include "infrastructure/dbuct_pns_gallium_runtime.hpp"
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

struct DbuctPnsCuriumManifestIntegrationTest : public ::testing::Test {
    static constexpr size_t k_budget = 64;
    static constexpr uint32_t k_seed = 42;
    static constexpr uint32_t k_seed_count = 8;
    static constexpr double k_exploration_constant = 1.414;
    static constexpr double k_grant_k = 0.1;
    static constexpr size_t k_tick_cap = 20000;
    static constexpr size_t k_untabled_tick_cap = 200;  // each episode goes deeper than the last, so it costs more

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

    std::unordered_set<uint32_t> ids(const std::vector<const char*>& names) {
        std::unordered_set<uint32_t> found;
        for (const char* name : names)
            found.insert(functors.id(name));
        return found;
    }

    dbuct_pns_curium_runtime make_curium(uint32_t initial_var_count, size_t budget, uint32_t seed,
                                         const std::vector<const char*>& tabled) {
        return dbuct_pns_curium_runtime{database, initial_goals, initial_var_count, budget, seed,
                                        k_exploration_constant, k_grant_k, ids(tabled)};
    }

    dbuct_pns_gallium_runtime make_gallium(uint32_t initial_var_count) {
        return dbuct_pns_gallium_runtime{database, initial_goals, initial_var_count, k_budget, k_seed,
                                         k_exploration_constant, k_grant_k};
    }

    std::set<solution> as_set(const std::vector<solution>& solutions) {
        return std::set<solution>(solutions.begin(), solutions.end());
    }

    // Solves the problem under several seeds; each must find exactly the expected solutions and then refute.
    void expect_answers(uint32_t var_count, const std::vector<const char*>& tabled, const std::set<solution>& expected) {
        for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
            dbuct_pns_curium_runtime curium = make_curium(var_count, k_budget, seed, tabled);
            const solve_record got = run(curium, var_count, k_tick_cap);
            EXPECT_EQ(as_set(got.solutions), expected) << "seed " << seed;
            EXPECT_TRUE(got.refuted) << "seed " << seed;
        }
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* var(uint32_t index) {
        return pool.make_var(index);
    }

    const expr* peano(size_t value) {
        const expr* number = atom("z");
        for (size_t step = 0; step < value; ++step)
            number = fun("s", {number});
        return number;
    }

    void push_fact(const expr* head) {
        database.push(rule{head, {}, 0});
    }

    // a -> b -> c -> a, and c -> d.
    void push_cyclic_graph() {
        push_fact(fun("edge", {atom("a"), atom("b")}));
        push_fact(fun("edge", {atom("b"), atom("c")}));
        push_fact(fun("edge", {atom("c"), atom("a")}));
        push_fact(fun("edge", {atom("c"), atom("d")}));
    }

    test_functors functors;
    db database;
    initial_goal_exprs initial_goals;
    expr_pool pool;
};

}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, WiringConstructsWithAnEmptyProblem) {
    EXPECT_NO_THROW((dbuct_pns_curium_manifest{database, initial_goals, 0, k_budget, k_seed, k_exploration_constant,
                                               k_grant_k, {}}));
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, AnEmptyProblemIsSolvedOnceThenRefuted) {
    dbuct_pns_curium_runtime curium = make_curium(0, k_budget, k_seed, {});
    ASSERT_TRUE(curium.next());
    EXPECT_TRUE(curium.solved());
    EXPECT_EQ(curium.decision_depth(), 0u);
    EXPECT_EQ(curium.resolution_depth(), 0u);
    EXPECT_FALSE(curium.next());
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, TheStepThatPicksTheQueryIsInNoDepthOrLemma) {
    initial_goals.push(atom("f"));
    database.push(rule{atom("f"), {atom("g")}, 0});
    push_fact(atom("g"));
    dbuct_pns_curium_runtime curium = make_curium(0, k_budget, k_seed, {});
    ASSERT_TRUE(curium.next());
    EXPECT_TRUE(curium.solved());
    EXPECT_EQ(curium.decision_depth(), 0u);
    EXPECT_EQ(curium.resolution_depth(), 2u);
    EXPECT_EQ(curium.derive_resolution_lemma().get_resolutions().size(), 1u);
    EXPECT_TRUE(curium.derive_decision_lemma().get_resolutions().empty());
    EXPECT_FALSE(curium.next());
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, LeftRecursionOverACycleFindsEveryNodeAndIsRefuted) {
    push_cyclic_graph();
    database.push(rule{fun("path", {var(0), var(1)}), {fun("edge", {var(0), var(1)})}, 0});
    database.push(rule{fun("path", {var(0), var(2)}), {fun("path", {var(0), var(1)}), fun("edge", {var(1), var(2)})}, 0});
    initial_goals.push(fun("path", {atom("a"), var(0)}));
    const std::set<solution> reachable{{atom("a")}, {atom("b")}, {atom("c")}, {atom("d")}};
    expect_answers(1, {"path"}, reachable);
    expect_answers(1, {"path", "edge"}, reachable);
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, TheSameRecursionWithoutTablesIsNeverRefuted) {
    push_cyclic_graph();
    database.push(rule{fun("path", {var(0), var(1)}), {fun("edge", {var(0), var(1)})}, 0});
    database.push(rule{fun("path", {var(0), var(2)}), {fun("path", {var(0), var(1)}), fun("edge", {var(1), var(2)})}, 0});
    initial_goals.push(fun("path", {atom("a"), var(0)}));
    dbuct_pns_gallium_runtime gallium = make_gallium(1);
    EXPECT_FALSE(run(gallium, 1, k_untabled_tick_cap).refuted);
    dbuct_pns_curium_runtime curium = make_curium(1, k_budget, k_seed, {});
    EXPECT_FALSE(run(curium, 1, k_untabled_tick_cap).refuted);
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, RecursionOnBothSidesFindsEveryPair) {
    push_cyclic_graph();
    database.push(rule{fun("path", {var(0), var(1)}), {fun("edge", {var(0), var(1)})}, 0});
    database.push(rule{fun("path", {var(0), var(2)}), {fun("path", {var(0), var(1)}), fun("path", {var(1), var(2)})}, 0});
    initial_goals.push(fun("path", {var(0), var(1)}));
    std::set<solution> expected;
    for (const char* from : {"a", "b", "c"}) {
        for (const char* to : {"a", "b", "c", "d"})
            expected.insert({atom(from), atom(to)});
    }
    expect_answers(2, {"path"}, expected);
}

// Walks of an even length from a, in the graph a -> b, b -> a, b -> c, end in a or c.
TEST_F(DbuctPnsCuriumManifestIntegrationTest, TablesThatWaitForEachOtherAreCompletedTogether) {
    push_fact(fun("edge", {atom("a"), atom("b")}));
    push_fact(fun("edge", {atom("b"), atom("a")}));
    push_fact(fun("edge", {atom("b"), atom("c")}));
    database.push(rule{fun("odd", {var(0), var(1)}), {fun("edge", {var(0), var(1)})}, 0});
    database.push(rule{fun("odd", {var(0), var(2)}), {fun("even", {var(0), var(1)}), fun("edge", {var(1), var(2)})}, 0});
    database.push(rule{fun("even", {var(0), var(2)}), {fun("odd", {var(0), var(1)}), fun("edge", {var(1), var(2)})}, 0});
    initial_goals.push(fun("even", {atom("a"), var(0)}));
    expect_answers(1, {"odd", "even"}, {{atom("a")}, {atom("c")}});
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, APredicateThatOnlyCallsItselfIsRefuted) {
    database.push(rule{fun("p", {var(0)}), {fun("p", {var(0)})}, 0});
    initial_goals.push(fun("p", {var(0)}));
    expect_answers(1, {"p"}, {});
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, AnAnswerWithAVariableIsUsedForEveryInstance) {
    push_fact(fun("same", {var(0), var(0)}));
    database.push(rule{fun("top", {var(0), var(1)}), {fun("same", {var(0), var(1)}), fun("pick", {var(0)})}, 0});
    push_fact(fun("pick", {atom("a")}));
    push_fact(fun("pick", {atom("b")}));
    initial_goals.push(fun("top", {var(0), var(1)}));
    expect_answers(2, {"same", "pick"}, {{atom("a"), atom("a")}, {atom("b"), atom("b")}});
}

// two(s(N)) needs two(N) twice, so a proof of two(30) without tables has over a billion steps.
TEST_F(DbuctPnsCuriumManifestIntegrationTest, ARepeatedSubproblemIsSolvedOnce) {
    push_fact(fun("two", {atom("z")}));
    database.push(rule{fun("two", {fun("s", {var(0)})}), {fun("two", {var(0)}), fun("two", {var(0)})}, 0});
    initial_goals.push(fun("two", {peano(30)}));
    dbuct_pns_curium_runtime curium = make_curium(0, k_budget, k_seed, {"two"});
    const solve_record got = run(curium, 0, k_tick_cap);
    EXPECT_EQ(got.solutions.size(), 1u);
    EXPECT_TRUE(got.refuted);
    dbuct_pns_gallium_runtime gallium = make_gallium(0);
    EXPECT_TRUE(run(gallium, 0, k_untabled_tick_cap).solutions.empty());
}

TEST_F(DbuctPnsCuriumManifestIntegrationTest, AnEndlessTableKeepsGivingAnswersAndIsNeverRefuted) {
    push_fact(fun("nat", {atom("z")}));
    database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
    initial_goals.push(fun("nat", {var(0)}));
    dbuct_pns_curium_runtime curium = make_curium(1, 4, k_seed, {"nat"});
    const solve_record got = run(curium, 1, 2000);
    EXPECT_FALSE(got.refuted);
    EXPECT_GE(got.solutions.size(), 10u);
    EXPECT_EQ(as_set(got.solutions).size(), got.solutions.size()) << "each model is reported once";
}

// The first solution is found while nat's table is still empty, which leaves its turn without a choice for the moment.
TEST_F(DbuctPnsCuriumManifestIntegrationTest, ASolutionFoundBeforeATableGrewIsNotReportedAgain) {
    push_fact(fun("nat", {atom("z")}));
    database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
    initial_goals.push(fun("nat", {var(0)}));
    for (uint32_t seed = 0; seed < 32; ++seed) {
        dbuct_pns_curium_runtime curium = make_curium(1, 4, seed, {"nat"});
        const solve_record got = run(curium, 1, 200);
        EXPECT_EQ(as_set(got.solutions).size(), got.solutions.size()) << "seed " << seed;
    }
}

// The query waits for lt answers of the first numbers while nat never stops growing, so it is answered only if the
// old answers of nat keep being tried again.
TEST_F(DbuctPnsCuriumManifestIntegrationTest, AnEndlessTableDoesNotStarveItsOldAnswers) {
    push_fact(fun("nat", {atom("z")}));
    database.push(rule{fun("nat", {fun("s", {var(0)})}), {fun("nat", {var(0)})}, 0});
    push_fact(fun("lt", {atom("z"), fun("s", {var(0)})}));
    database.push(rule{fun("lt", {fun("s", {var(0)}), fun("s", {var(1)})}), {fun("lt", {var(0), var(1)})}, 0});
    initial_goals.push(fun("nat", {var(0)}));
    initial_goals.push(fun("lt", {var(0), peano(7)}));
    std::set<solution> expected;
    for (size_t value = 0; value < 7; ++value)
        expected.insert({peano(value)});
    for (uint32_t seed = 0; seed < k_seed_count; ++seed) {
        dbuct_pns_curium_runtime curium = make_curium(1, k_budget, seed, {"nat", "lt"});
        EXPECT_EQ(as_set(run(curium, 1, 2000).solutions), expected) << "seed " << seed;
    }
}

// Random programs over a few constants, recursion of any shape included. Their answers are also computed bottom up,
// by applying every rule to every choice of constants until nothing new follows.
TEST_F(DbuctPnsCuriumManifestIntegrationTest, RandomRecursiveProgramsGiveExactlyTheirBottomUpAnswers) {
    using ground_atom = std::array<uint32_t, 3>;
    struct flat_rule {
        std::vector<ground_atom> atoms;  // the head, then the body; an argument from k_constants on is a variable
    };
    static constexpr uint32_t k_constants = 3;
    static constexpr uint32_t k_predicates = 3;
    static constexpr uint32_t k_variables = 3;
    static constexpr size_t k_assignments = 27;
    const std::array<const char*, k_constants> constants{"a", "b", "c"};
    const std::array<const char*, k_predicates> predicates{"p", "q", "r"};

    for (uint32_t program = 0; program < 150; ++program) {
        std::mt19937 rng(program);
        database = db{};
        initial_goals = initial_goal_exprs{};
        std::vector<flat_rule> rules;
        const size_t fact_count = 2 + rng() % 4;
        const size_t rule_count = fact_count + 1 + rng() % 4;
        for (size_t made = 0; made < rule_count; ++made) {
            const bool fact = made < fact_count;
            const size_t atom_count = fact ? 1 : 2 + rng() % 2;
            const uint32_t argument_count = fact ? k_constants : k_constants + k_variables;
            flat_rule next;
            for (size_t made_atoms = 0; made_atoms < atom_count; ++made_atoms) {
                const uint32_t predicate = rng() % k_predicates;
                const uint32_t left = rng() % argument_count;
                const uint32_t right = rng() % argument_count;
                next.atoms.push_back({predicate, left, right});
            }
            std::vector<const expr*> exprs;
            for (const ground_atom& flat : next.atoms) {
                std::vector<const expr*> args;
                for (const uint32_t argument : {flat[1], flat[2]})
                    args.push_back(argument < k_constants ? atom(constants[argument]) : var(argument - k_constants));
                exprs.push_back(fun(predicates[flat[0]], args));
            }
            database.push(rule{exprs[0], std::vector<const expr*>(exprs.begin() + 1, exprs.end()), 0});
            rules.push_back(next);
        }

        std::set<ground_atom> facts;
        size_t known_before = 0;
        do {
            known_before = facts.size();
            for (const flat_rule& applied : rules) {
                for (size_t assignment = 0; assignment < k_assignments; ++assignment) {
                    const std::array<uint32_t, k_constants + k_variables> values{
                        0, 1, 2, static_cast<uint32_t>(assignment % 3), static_cast<uint32_t>(assignment / 3 % 3),
                        static_cast<uint32_t>(assignment / 9)};
                    bool holds = true;
                    for (size_t body = 1; body < applied.atoms.size(); ++body) {
                        const ground_atom& needed = applied.atoms[body];
                        holds = holds && facts.contains({needed[0], values[needed[1]], values[needed[2]]});
                    }
                    if (!holds)
                        continue;
                    const ground_atom& head = applied.atoms[0];
                    facts.insert({head[0], values[head[1]], values[head[2]]});
                }
            }
        } while (facts.size() != known_before);

        // A head variable that its body never binds stands for every constant, so the query ranges over them too.
        for (const char* constant : constants)
            push_fact(fun("constant", {atom(constant)}));
        initial_goals.push(fun("p", {var(0), var(1)}));
        initial_goals.push(fun("constant", {var(0)}));
        initial_goals.push(fun("constant", {var(1)}));
        std::set<solution> expected;
        for (const ground_atom& fact : facts) {
            if (fact[0] != 0)
                continue;
            expected.insert({atom(constants[fact[1]]), atom(constants[fact[2]])});
        }
        dbuct_pns_curium_runtime curium = make_curium(2, 16, program, {"p", "q", "r"});
        const solve_record got = run(curium, 2, k_tick_cap);
        EXPECT_EQ(as_set(got.solutions), expected) << "program " << program;
        EXPECT_TRUE(got.refuted) << "program " << program;
    }
}
