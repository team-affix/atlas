// Integration: function files read by the parser and evaluated by the real function_evaluator, pattern_matcher,
// identical_expr_checker, pattern_variable_binder and overlay bind map, over the bindings of a search.
//
// The contract checked here: a function only looks. It tells variables from functors under the search's bindings,
// takes a functor of any name apart, commits to the first line whose guard holds, hands results back by unifying
// its arguments, and nothing it binds reaches the search.

#include <algorithm>
#include <fstream>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/frame_bump_allocator.hpp"
#include "infrastructure/function_evaluator.hpp"
#include "infrastructure/function_store.hpp"
#include "infrastructure/functor_names.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/guide_matcher.hpp"
#include "infrastructure/identical_expr_checker.hpp"
#include "infrastructure/non_backtracking_var_sequencer.hpp"
#include "infrastructure/pattern_matcher.hpp"
#include "infrastructure/pattern_variable_binder.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "infrastructure/rollback_unifier.hpp"
#include "infrastructure/trailed_bind_map.hpp"
#include "infrastructure/unifier.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/expr_visitor.hpp"
#include "parser/hpp/function_body_visitor.hpp"
#include "parser/hpp/functions_visitor.hpp"
#include "parser/hpp/guide_visitor.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockListActiveGoals {
    MOCK_METHOD(const std::set<const goal_lineage*>&, list_active_goals, (), (const));
};

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct FunctionEvaluationIntegrationTest : public ::testing::Test {
    using binding_log_t   = pns_binding_log<globalizer>;
    using scratch_t       = pns_overlay_bind_map<globalizer, binding_log_t>;
    using bind_map_t      = trailed_bind_map<scratch_t, scratch_t, scratch_t>;
    using unifier_t       = unifier<globalizer, bind_map_t>;
    using rollback_t      = rollback_unifier<unifier_t, bind_map_t, bind_map_t>;
    using checker_t       = identical_expr_checker<bind_map_t, globalizer>;
    using matcher_t       = pattern_matcher<bind_map_t, checker_t>;
    using binder_t        = pattern_variable_binder<globalizer, bind_map_t>;
    using evaluator_t     = function_evaluator<function_store, matcher_t, frame_bump_allocator, binder_t, bind_map_t,
                                               expr_pool, expr_pool, rollback_t, bind_map_t, bind_map_t>;

    using guide_matcher_t = guide_matcher<NiceMock<MockListActiveGoals>, NiceMock<MockGetGoalExpr>, matcher_t,
                                          frame_bump_allocator, binder_t, evaluator_t, bind_map_t,
                                          frame_bump_allocator>;

    static constexpr uint32_t k_search_frame = 0;

    FunctionEvaluationIntegrationTest() {
        std::ifstream terms("cli/examples/arithmetic/terms.fn");
        std::stringstream terms_text;
        terms_text << terms.rdbuf();
        load(terms_text.str());
        load(R"(
            less(zero, suc(_)).
            less(suc(X), suc(Y)) => less(X, Y).

            min(X, Y, M) | less(X, Y) => M = X.
            min(_, Y, M) => M = Y.

            plus(zero, Y, Z) => Z = Y.
            plus(suc(X), Y, Z) => plus(X, Y, R), Z = suc(R).

            times(zero, _, Z) => Z = zero.
            times(suc(X), Y, Z) => times(X, Y, P), plus(Y, P, Z).

            split([A, B], P) => P = pair(A, B).

            is_suc(T) => T =.. [suc | _].
            not_suc(T) => !(T =.. [suc | _]).
            same_name(A, B) => A =.. [F | _], B =.. [F | _].
            binary(T) => T =.. [_, _, _].
            constant(T) => T =.. [_].

            swap(T, S) | T =.. [F, A, B] => S =.. [F, B, A].
            wrap(T, W) => W =.. [box, T].
            named(F, Args, T) => T =.. [F | Args].

            can_unify(A, B) => unify(A, B, [], _).
            become_the_same(A, B) => unify(A, B, [], Bs), resolve(A, Bs, X), resolve(B, Bs, Y), same(X, Y).

            first_known([T | _]) | known(T) => is_suc(T).
            first_known([_ | Ts]) => first_known(Ts).
        )");
    }

    void load(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.functions();
        ASSERT_EQ(parser.getNumberOfSyntaxErrors(), 0);
        functions_visitor fv{pool, pool, functions, functor_map, next_functor_id};
        fv.visitFunctions(ctx);
    }

    // Reads an expr of the search, where X, Y, Z and W are the search's variables 0 to 3.
    const expr* read(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.expr();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        expr_visitor ev{pool, pool, var_seq, var_map, functor_map, next_functor_id};
        return std::any_cast<const expr*>(ev.visitExpr(ctx));
    }

    // Binds a variable of the search as the search would.
    void bind(const std::string& variable, const std::string& value) {
        binding_log.record_binding(var_map.at(variable), {read(value), k_search_frame});
    }

    // Takes a frame as a guide does once its goals matched: its variables 0 to 3 stand for the search's X, Y, Z and W.
    uint32_t open_guide_frame() {
        const uint32_t frame_offset = frames.bump(var_seq.peek());
        std::vector<std::optional<framed_expr>> matched;
        for (uint32_t index = 0; index < 4; ++index)
            matched.push_back(framed_expr{pool.make_var(index), k_search_frame});
        binder.bind_pattern_variables(frame_offset, matched);
        return frame_offset;
    }

    // Asks conditions about the search's exprs, then drops what asking bound and bumped, as a guide does.
    bool holds(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.functionBody();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        function_body_visitor bv{pool, pool, var_seq, var_map, functor_map, next_functor_id};
        const auto conditions = std::any_cast<std::vector<const expr*>>(bv.visitFunctionBody(ctx));
        const bool held = evaluator.holds_all(conditions, open_guide_frame());
        bind_map.clear_bindings();
        frames.reset();
        return held;
    }

    // Asks a guide of one line about a goal of the search, the only active one.
    bool guide_matches(const std::string& guide_text, const std::string& goal_text) {
        antlr4::ANTLRInputStream stream(guide_text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.guide();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << guide_text;
        guide_visitor gv{pool, pool, functor_map, next_functor_id};
        const guide asked = std::any_cast<guide>(gv.visitGuide(ctx));
        const goal_lineage goal{nullptr, 0};
        const std::set<const goal_lineage*> active{&goal};
        ON_CALL(active_goals, list_active_goals()).WillByDefault(ReturnRef(active));
        ON_CALL(goal_exprs, get(&goal)).WillByDefault(Return(framed_expr{read(goal_text), k_search_frame}));
        return guides.matches(asked, &goal);
    }

    // A number as the search writes it: suc around zero that many times.
    std::string peano(size_t number) {
        std::string text = "zero";
        for (size_t i = 0; i < number; ++i)
            text = "suc(" + text + ")";
        return text;
    }

    // A list of numbers as the search writes it.
    std::string peano_list(const std::vector<size_t>& numbers) {
        std::string text = "[";
        for (size_t index = 0; index < numbers.size(); ++index)
            text += (index == 0 ? "" : ", ") + peano(numbers[index]);
        return text + "]";
    }

    // A random expr over the search's X, Y and Z, at most that deep.
    const expr* random_expr(std::mt19937& random, size_t depth) {
        const std::vector<const expr*> leaves{pool.make_var(0), pool.make_var(1), pool.make_var(2), read("a"),
                                              read("b")};
        if (depth == 0 || random() % 3 == 0)
            return leaves[random() % leaves.size()];
        const expr* left = random_expr(random, depth - 1);
        if (random() % 2 == 0)
            return pool.make_functor(functor_map.at("g"), {left});
        return pool.make_functor(functor_map.at("f"), {left, random_expr(random, depth - 1)});
    }

    globalizer globalize;
    expr_pool pool;
    expr_pool built_pool;
    non_backtracking_var_sequencer var_seq{4};
    std::map<std::string, uint32_t> var_map{{"X", 0}, {"Y", 1}, {"Z", 2}, {"W", 3}};
    std::map<std::string, uint32_t> functor_map;
    uint32_t next_functor_id{k_first_user_functor_id};
    function_store functions;
    binding_log_t binding_log{globalize};
    scratch_t scratch{globalize, binding_log};
    bind_map_t bind_map{scratch, scratch, scratch};
    unifier_t guide_unifier{globalize, &bind_map};
    rollback_t rollback{guide_unifier, bind_map, bind_map};
    checker_t checker{bind_map, globalize};
    matcher_t matcher{bind_map, checker};
    binder_t binder{globalize, bind_map};
    frame_bump_allocator frames{k_first_guide_frame_offset};
    evaluator_t evaluator{functions, matcher, frames, binder, bind_map, built_pool, built_pool, rollback, bind_map,
                          bind_map};
    NiceMock<MockListActiveGoals> active_goals;
    NiceMock<MockGetGoalExpr> goal_exprs;
    guide_matcher_t guides{active_goals, goal_exprs, matcher, frames, binder, evaluator, bind_map, frames};
};

}

TEST_F(FunctionEvaluationIntegrationTest, AVariableIsToldFromAFunctorUnderTheSearchsBindings) {
    EXPECT_TRUE(holds("?X"));
    EXPECT_FALSE(holds("known(X)"));
    EXPECT_TRUE(holds("known(suc(X))"));
    bind("X", "suc(Y)");
    EXPECT_FALSE(holds("?X"));
    EXPECT_TRUE(holds("known(X)"));
    EXPECT_TRUE(holds("?Y"));
}

TEST_F(FunctionEvaluationIntegrationTest, AChainOfBoundVariablesIsFollowedToItsEnd) {
    bind("Y", "X");
    bind("Z", "Y");
    EXPECT_TRUE(holds("?Z"));
    EXPECT_TRUE(holds("same(Z, X)"));
    bind("X", "zero");
    EXPECT_TRUE(holds("known(Z)"));
    EXPECT_TRUE(holds("same(Z, zero)"));
}

TEST_F(FunctionEvaluationIntegrationTest, ARepeatedVariableAsksWhetherTwoExprsAreTheSameNow) {
    EXPECT_TRUE(holds("same(X, X)"));
    EXPECT_FALSE(holds("same(X, Y)"));
    EXPECT_TRUE(holds("!(same(X, Y))"));
    EXPECT_TRUE(holds("same(f(X, g(Y)), f(X, g(Y)))"));
    EXPECT_FALSE(holds("same(f(X, g(Y)), f(X, g(Z)))"));
    bind("Z", "Y");
    EXPECT_TRUE(holds("same(f(X, g(Y)), f(X, g(Z)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AFunctorOfAnyNameAndSizeIsTakenApart) {
    EXPECT_TRUE(holds("ground(zero)"));
    EXPECT_TRUE(holds("ground(f(a, g(b, c), [d, e]))"));
    EXPECT_FALSE(holds("ground(X)"));
    EXPECT_FALSE(holds("ground(f(a, g(b, X)))"));
    EXPECT_FALSE(holds("ground([a, b | X])"));
    bind("X", "[c]");
    EXPECT_TRUE(holds("ground([a, b | X])"));
    EXPECT_TRUE(holds("ground(f(a, g(b, X)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AGuardThatFailsLeavesTheCallToTheNextLine) {
    EXPECT_TRUE(holds("occurs(X, X)"));
    EXPECT_TRUE(holds("occurs(X, f(a, g(X)))"));
    EXPECT_TRUE(holds("occurs(X, f(g(X), a))"));
    EXPECT_FALSE(holds("occurs(X, f(a, g(Y)))"));
    EXPECT_FALSE(holds("occurs(X, a)"));
    EXPECT_FALSE(holds("occurs(X, Y)"));
    EXPECT_TRUE(holds("occurs(g(X), f(a, g(X)))"));
    bind("Y", "h(X)");
    EXPECT_TRUE(holds("occurs(X, f(a, g(Y)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AGuardThatHoldsDecidesTheCallEvenIfTheBodyFails) {
    EXPECT_TRUE(holds("first_known([X, Y, suc(zero), zero])"));
    EXPECT_FALSE(holds("first_known([X, zero, suc(zero)])")) << "zero is the first known one, and it is no suc";
    EXPECT_FALSE(holds("first_known([X, Y])"));
}

TEST_F(FunctionEvaluationIntegrationTest, ACallHandsBackWhatTheLineThatDecidedItUnified) {
    EXPECT_TRUE(holds("min(suc(zero), suc(suc(zero)), suc(zero))"));
    EXPECT_TRUE(holds("min(suc(suc(zero)), suc(zero), suc(zero))"));
    EXPECT_FALSE(holds("min(suc(zero), suc(suc(zero)), suc(suc(zero)))"));
    EXPECT_TRUE(holds("min(suc(zero), zero, M), same(M, zero)"));
}

TEST_F(FunctionEvaluationIntegrationTest, ABodyComputesWithWhatOtherCallsHandBack) {
    EXPECT_TRUE(holds("plus(suc(zero), suc(suc(zero)), suc(suc(suc(zero))))"));
    EXPECT_FALSE(holds("plus(suc(zero), suc(suc(zero)), suc(suc(zero)))"));
    EXPECT_TRUE(holds("times(suc(suc(zero)), suc(suc(suc(zero))), Six), "
                      "same(Six, suc(suc(suc(suc(suc(suc(zero)))))))"));
    EXPECT_TRUE(holds("times(suc(suc(zero)), suc(suc(suc(zero))), A), "
                      "times(suc(suc(suc(zero))), suc(suc(zero)), B), same(A, B)"));
    EXPECT_TRUE(holds("plus(suc(zero), zero, P), plus(P, P, Q), less(P, Q)"));
}

TEST_F(FunctionEvaluationIntegrationTest, WhatIsHandedBackIsBuiltOverTheSearchsExprs) {
    EXPECT_TRUE(holds("plus(suc(zero), X, suc(R)), same(R, X)"));
    bind("X", "suc(Y)");
    EXPECT_TRUE(holds("plus(suc(zero), X, suc(suc(R))), same(R, Y)"));
    EXPECT_TRUE(holds("?Y"));
}

TEST_F(FunctionEvaluationIntegrationTest, AnArgumentWithAShapeIsUnifiedWithWhatIsHandedBack) {
    EXPECT_TRUE(holds("split([zero, suc(zero)], pair(A, B)), less(A, B)"));
    EXPECT_FALSE(holds("split([zero, suc(zero)], triple(A, B))"));
    EXPECT_TRUE(holds("split([X, X], pair(A, A))"));
    EXPECT_FALSE(holds("same(X, Y)"));
    EXPECT_TRUE(holds("split([X, Y], pair(A, A)), same(X, Y)")) << "X and Y are made the same";
    EXPECT_FALSE(holds("split([zero, suc(zero)], pair(A, A))"));
    EXPECT_TRUE(holds("plus(suc(zero), X, suc(zero)), same(X, zero)")) << "X is made zero";
    EXPECT_FALSE(holds("plus(suc(zero), X, zero)"));
    EXPECT_FALSE(holds("split([zero], pair(A, B))")) << "no line of split matches";
    EXPECT_FALSE(holds("same(X, Y)")) << "nothing of that is left";
}

TEST_F(FunctionEvaluationIntegrationTest, AnEqualsSignUnifiesAndWhatItBindsIsSeenByWhatFollows) {
    EXPECT_TRUE(holds("X = suc(zero), !?X, known(X), suc(N) = X, same(N, zero)"));
    EXPECT_TRUE(holds("f(X, b) = f(a, Y), same(X, a), same(Y, b)"));
    EXPECT_TRUE(holds("X = Y, same(X, Y), Y = zero, same(X, zero)"));
    EXPECT_FALSE(holds("X = suc(zero), X = zero"));
    EXPECT_FALSE(holds("X = suc(X)")) << "X cannot be inside itself";
    EXPECT_FALSE(holds("f(X, X) = f(a, b)"));
    bind("Z", "suc(W)");
    EXPECT_TRUE(holds("Z = suc(zero), same(W, zero)"));
    EXPECT_FALSE(holds("Z = zero"));
}

TEST_F(FunctionEvaluationIntegrationTest, WhatAFunctionUnifiesIsSeenByItsCaller) {
    load("set(V) => V = a.");
    EXPECT_TRUE(holds("set(X), !?X, a = X"));
    EXPECT_FALSE(holds("set(X), b = X"));
    EXPECT_FALSE(holds("X = b, set(X)"));
}

// never does not hold. In try the guard binds V and then fails, so the next line is tried with V unbound again. In
// commit the body fails after V was bound, so the call does not hold, and outer's guard takes the binding back.
TEST_F(FunctionEvaluationIntegrationTest, WhatWasBoundIsTakenBackWhenTheConditionsAroundItDoNotHold) {
    load(R"(
        try(V, Which) | V = a, never(V) => Which = first.
        try(V, Which) | ?V => Which = second.
        commit(V) => V = a, never(V).
        outer(V, Which) | commit(V) => Which = first.
        outer(V, Which) | ?V => Which = second.
    )");
    EXPECT_TRUE(holds("try(X, second), ?X"));
    EXPECT_TRUE(holds("outer(X, second), ?X"));
    EXPECT_TRUE(holds("!(f(X, a) = f(b, c)), ?X")) << "X was bound to b before a and c clashed";
    EXPECT_TRUE(holds("!!(X = a), ?X")) << "a negation keeps nothing, whether what it negates held or not";
    EXPECT_TRUE(holds("!(never(X)), ?X"));
}

TEST_F(FunctionEvaluationIntegrationTest, NothingAGuardUnifiesReachesTheSearch) {
    EXPECT_TRUE(holds("X = suc(Y), Y = zero, Z =.. [f, X], f(suc(zero)) = Z"));
    EXPECT_TRUE(holds("?X, ?Y, ?Z"));
    EXPECT_EQ(binding_log.find(var_map.at("X")), nullptr);
    EXPECT_EQ(binding_log.find(var_map.at("Y")), nullptr);
    EXPECT_EQ(binding_log.find(var_map.at("Z")), nullptr);
}

TEST_F(FunctionEvaluationIntegrationTest, AMatchNeverBindsAVariableOfTheSearch) {
    EXPECT_FALSE(holds("less(X, suc(zero))")) << "a rule would answer X = zero; a function only looks";
    EXPECT_TRUE(holds("!(less(X, suc(zero)))"));
    EXPECT_TRUE(holds("less(zero, suc(X))"));
    EXPECT_TRUE(holds("less(suc(zero), suc(suc(X)))"));
    EXPECT_FALSE(holds("less(suc(zero), suc(X))"));
    EXPECT_TRUE(holds("?X")) << "X is still unbound after all of that";
    EXPECT_EQ(binding_log.find(var_map.at("X")), nullptr);
}

TEST_F(FunctionEvaluationIntegrationTest, ADecompositionComparesWhatAlreadyHasAValueAndBindsTheRest) {
    EXPECT_TRUE(holds("is_suc(suc(X))"));
    EXPECT_FALSE(holds("is_suc(zero)"));
    EXPECT_FALSE(holds("is_suc(X)"));
    EXPECT_FALSE(holds("not_suc(suc(X))"));
    EXPECT_TRUE(holds("not_suc(zero)"));
    EXPECT_TRUE(holds("not_suc(X)"));
    EXPECT_TRUE(holds("same_name(f(a), f(b, c))"));
    EXPECT_FALSE(holds("same_name(f(a), g(a))"));
    EXPECT_FALSE(holds("same_name(f(a), X)"));
    EXPECT_TRUE(holds("binary(f(X, Y))"));
    EXPECT_FALSE(holds("binary(f(X))"));
    EXPECT_FALSE(holds("binary(f(X, Y, Z))"));
    EXPECT_TRUE(holds("constant(zero)"));
    EXPECT_TRUE(holds("constant([])"));
    EXPECT_FALSE(holds("constant(suc(zero))"));
    bind("X", "suc(Y)");
    EXPECT_TRUE(holds("is_suc(X)"));
    EXPECT_TRUE(holds("same_name(X, suc(zero))"));
}

TEST_F(FunctionEvaluationIntegrationTest, ACallOfAFunctionNobodyWroteDoesNotHold) {
    EXPECT_FALSE(holds("nobody_wrote_this(X)"));
    EXPECT_TRUE(holds("!(nobody_wrote_this(X))"));
    EXPECT_FALSE(holds("same(X)")) << "same takes two arguments";
}

TEST_F(FunctionEvaluationIntegrationTest, ExprsThatAreApartNeverUnify) {
    EXPECT_FALSE(holds("apart(X, zero)"));
    EXPECT_FALSE(holds("apart(suc(X), suc(Y))"));
    EXPECT_FALSE(holds("apart(f(X), f(X))"));
    EXPECT_TRUE(holds("apart(suc(X), zero)"));
    EXPECT_TRUE(holds("apart(f(a), f(a, b))"));
    EXPECT_TRUE(holds("apart(f(X, a), f(Y, b))"));
    EXPECT_FALSE(holds("apart(X, suc(X))")) << "these never unify either, but apart does not look that far";

    // Random exprs: whenever apart holds, the real unifier must fail, and same holds exactly for one and the same expr.
    const std::vector<const expr*> leaves{read("X"), read("Y"), read("Z"), read("a"), read("b")};
    read("f(g(a), a)");
    const uint32_t unary = functor_map.at("g");
    const uint32_t binary = functor_map.at("f");
    const uint32_t apart = functor_map.at("apart");
    const uint32_t same = functor_map.at("same");
    std::mt19937 random(1);
    std::vector<const expr*> made = leaves;
    for (size_t i = 0; i < 300; ++i) {
        const expr* left = made[random() % made.size()];
        const expr* right = made[random() % made.size()];
        made.push_back(random() % 2 == 0 ? pool.make_functor(unary, {left}) : pool.make_functor(binary, {left, right}));
    }
    size_t apart_count = 0;
    size_t same_count = 0;
    for (size_t i = 0; i < 3000; ++i) {
        const expr* left = made[random() % made.size()];
        const expr* right = made[random() % made.size()];
        const expr* asked_same = pool.make_functor(same, {left, right});
        const expr* asked_apart = pool.make_functor(apart, {left, right});
        const uint32_t frame_offset = open_guide_frame();
        const bool held_same = evaluator.holds(asked_same, frame_offset);
        EXPECT_EQ(held_same, left == right);
        const bool held_apart = evaluator.holds(asked_apart, frame_offset);
        bind_map.clear_bindings();
        frames.reset();
        same_count += held_same ? 1 : 0;
        if (!held_apart)
            continue;
        ++apart_count;
        dbuct_bind_map<globalizer> real_bindings{globalize};
        unifier<globalizer, dbuct_bind_map<globalizer>> real_unifier{globalize, &real_bindings};
        auto unification = real_unifier.unify({left, k_search_frame}, {right, k_search_frame});
        while (!unification.done()) {
            unification.resume();
            if (unification.has_yield())
                unification.consume_yield();
        }
        EXPECT_FALSE(unification.result());
    }
    EXPECT_GT(apart_count, 100);
    EXPECT_GT(same_count, 0);
}

TEST_F(FunctionEvaluationIntegrationTest, AListOfANameAndArgumentsBuildsAFunctor) {
    EXPECT_TRUE(holds("swap(pair(zero, suc(zero)), pair(suc(zero), zero))"));
    EXPECT_TRUE(holds("swap(f(X, Y), S), same(S, f(Y, X))"));
    EXPECT_TRUE(holds("wrap(X, box(B)), same(B, X), ?B"));
    EXPECT_TRUE(holds("named(f, [X, zero], T), same(T, f(X, zero))"));
    EXPECT_TRUE(holds("named(zero, [], zero)"));
    EXPECT_TRUE(holds("named(f, [a, b], T), swap(T, U), swap(T, f(b, a)), swap(U, T)"));
    EXPECT_FALSE(holds("named(X, [zero], T)")) << "the name is an unbound variable, and so is what to build";
    EXPECT_TRUE(holds("named(X, [zero], g(zero)), same(X, g)")) << "g(zero) is taken apart instead, and names X";
    bind("X", "g");
    EXPECT_TRUE(holds("named(X, [zero], T), same(T, g(zero))"));
}

TEST_F(FunctionEvaluationIntegrationTest, WhatIsNoNameFollowedByAListThatEndsBuildsNothing) {
    EXPECT_FALSE(holds("named(f(a), [zero], T)")) << "the name has arguments";
    EXPECT_FALSE(holds("named(f, [zero | X], T)")) << "the list does not end";
    EXPECT_FALSE(holds("named(f, zero, T)"));
    EXPECT_FALSE(holds("named(f, X, T)"));
}

TEST_F(FunctionEvaluationIntegrationTest, ADecompositionUnifiesItsListWithTheNameAndArguments) {
    EXPECT_TRUE(holds("X =.. [f, zero], !?X, f(zero) = X")) << "an unbound variable is built into";
    EXPECT_TRUE(holds("suc(Y) =.. [suc, zero], same(Y, zero)")) << "Y is made zero";
    EXPECT_FALSE(holds("suc(zero) =.. [suc, suc(_)]"));
    EXPECT_FALSE(holds("suc(Y) =.. [pred, zero]"));
    EXPECT_TRUE(holds("f(X, Y) =.. [F, A, A], same(X, Y), same(F, f)"));
    EXPECT_FALSE(holds("X =.. [F, zero]")) << "nothing says what the name is";
    EXPECT_FALSE(holds("X =.. [f, X]")) << "X cannot be inside itself";
    bind("X", "suc(Y)");
    EXPECT_TRUE(holds("X =.. [suc, zero], same(Y, zero)"));
    EXPECT_TRUE(holds("?Y"));
    EXPECT_EQ(binding_log.find(var_map.at("Y")), nullptr);
}

TEST_F(FunctionEvaluationIntegrationTest, UnifiedGivesWhatTwoExprsBecomeAndBindsNothing) {
    EXPECT_TRUE(holds("unified(f(X, b), f(a, Y), f(a, b))"));
    EXPECT_TRUE(holds("unified(f(X, Y), f(Y, a), R), same(R, f(a, a))"));
    EXPECT_TRUE(holds("unified(f(X, g(Y)), f(Z, Z), R), same(R, f(g(Y), g(Y)))"));
    EXPECT_TRUE(holds("unified(X, Y, R), ?R"));
    EXPECT_FALSE(holds("unified(f(X, X), f(a, b), R)")) << "X cannot be both";
    EXPECT_FALSE(holds("unified(X, suc(X), R)")) << "X cannot be inside itself";
    EXPECT_FALSE(holds("unified(f(X, Y), f(Y, g(X)), R)"));
    EXPECT_FALSE(holds("unified(f(a), f(a, b), R)"));
    EXPECT_TRUE(holds("?X, ?Y, ?Z"));
    bind("X", "a");
    EXPECT_FALSE(holds("unified(f(X), f(b), R)"));
    EXPECT_TRUE(holds("unified(f(X, Y), f(Y, X), f(a, a))"));
    EXPECT_TRUE(holds("?Y"));
    EXPECT_EQ(binding_log.find(var_map.at("Y")), nullptr);
}

// The function says two exprs unify exactly when the search's own unifier does, and then they do become the same.
TEST_F(FunctionEvaluationIntegrationTest, UnifyAgreesWithTheSearchsUnifierOnRandomExprs) {
    read("f(g(a), b)");
    std::mt19937 random(1);
    size_t unified_count = 0;
    size_t clashed_count = 0;
    for (size_t i = 0; i < 1500; ++i) {
        const expr* left = random_expr(random, 3);
        const expr* right = random_expr(random, 3);
        const expr* can = pool.make_functor(functor_map.at("can_unify"), {left, right});
        const expr* become = pool.make_functor(functor_map.at("become_the_same"), {left, right});
        const uint32_t frame_offset = open_guide_frame();
        const bool could = evaluator.holds(can, frame_offset);
        const bool became = evaluator.holds(become, frame_offset);
        const expr* same = pool.make_functor(functor_map.at("same"), {left, right});
        const bool built_in = evaluator.holds_all(
            {pool.make_functor(k_unify_functor_id, {left, right}), same}, frame_offset);
        bind_map.clear_bindings();
        frames.reset();
        dbuct_bind_map<globalizer> real_bindings{globalize};
        unifier<globalizer, dbuct_bind_map<globalizer>> real_unifier{globalize, &real_bindings};
        auto unification = real_unifier.unify({left, k_search_frame}, {right, k_search_frame});
        while (!unification.done()) {
            unification.resume();
            if (unification.has_yield())
                unification.consume_yield();
        }
        EXPECT_EQ(could, unification.result());
        EXPECT_EQ(became, could);
        EXPECT_EQ(built_in, unification.result()) << "= unifies as the search does, and then the two are the same";
        unified_count += could ? 1 : 0;
        clashed_count += could ? 0 : 1;
    }
    EXPECT_GT(unified_count, 100);
    EXPECT_GT(clashed_count, 100);
}

TEST_F(FunctionEvaluationIntegrationTest, PlusAndTimesAgreeWithTheNumbers) {
    std::mt19937 random(1);
    for (size_t i = 0; i < 40; ++i) {
        const size_t left = random() % 7;
        const size_t right = random() % 7;
        const std::string arguments = "(" + peano(left) + ", " + peano(right) + ", ";
        EXPECT_TRUE(holds("plus" + arguments + peano(left + right) + ")")) << left << " + " << right;
        EXPECT_TRUE(holds("times" + arguments + peano(left * right) + ")")) << left << " * " << right;
        EXPECT_FALSE(holds("times" + arguments + peano(left * right + 1) + ")")) << left << " * " << right;
        EXPECT_TRUE(holds("times" + arguments + "P), same(P, " + peano(left * right) + ")"));
    }
}

// A larger program: lists of numbers that are joined, turned around, counted, sorted and searched, each function built
// on the ones before it. Every answer is checked against the same computation done here.
TEST_F(FunctionEvaluationIntegrationTest, AProgramOverListsAgreesWithTheSameComputationDoneHere) {
    load(R"(
        append([], Ys, Zs) => Zs = Ys.
        append([X | Xs], Ys, Zs) => append(Xs, Ys, Rest), Zs = [X | Rest].

        reverse(Xs, Ys) => reverse_onto(Xs, [], Ys).
        reverse_onto([], Done, Ys) => Ys = Done.
        reverse_onto([X | Xs], Done, Ys) => reverse_onto(Xs, [X | Done], Ys).

        length([], N) => N = zero.
        length([_ | Xs], N) => length(Xs, M), N = suc(M).

        total([], N) => N = zero.
        total([X | Xs], N) => total(Xs, M), plus(X, M, N).

        member(X, [X | _]).
        member(X, [_ | Xs]) => member(X, Xs).

        nth(zero, [X | _], Found) => Found = X.
        nth(suc(N), [_ | Xs], Found) => nth(N, Xs, Found).

        sort([], Sorted) => Sorted = [].
        sort([X | Xs], Sorted) => sort(Xs, Rest), insert(X, Rest, Sorted).
        insert(X, [], Out) => Out = [X].
        insert(X, [Y | Ys], Out) | less(Y, X) => insert(X, Ys, Rest), Out = [Y | Rest].
        insert(X, Ys, Out) => Out = [X | Ys].

        largest([X], M) => M = X.
        largest([X | Xs], M) => largest(Xs, L), larger(X, L, M).
        larger(X, Y, M) | less(X, Y) => M = Y.
        larger(X, _, M) => M = X.

        without_repeats([], Out) => Out = [].
        without_repeats([X | Xs], Out) | member(X, Xs) => without_repeats(Xs, Out).
        without_repeats([X | Xs], Out) => without_repeats(Xs, Rest), Out = [X | Rest].
    )");
    std::mt19937 random(7);
    for (size_t round = 0; round < 60; ++round) {
        std::vector<size_t> first(random() % 7);
        std::vector<size_t> second(random() % 4);
        for (size_t& number : first)
            number = random() % 6;
        for (size_t& number : second)
            number = random() % 6;
        const std::string list = peano_list(first);

        std::vector<size_t> joined = first;
        joined.insert(joined.end(), second.begin(), second.end());
        EXPECT_TRUE(holds("append(" + list + ", " + peano_list(second) + ", J), same(J, " + peano_list(joined) + ")"));

        const std::vector<size_t> reversed(first.rbegin(), first.rend());
        EXPECT_TRUE(holds("reverse(" + list + ", R), same(R, " + peano_list(reversed) + ")")) << list;
        EXPECT_TRUE(holds("reverse(" + list + ", R), reverse(R, B), same(B, " + list + ")")) << list;

        size_t sum = 0;
        for (const size_t number : first)
            sum += number;
        EXPECT_TRUE(holds("length(" + list + ", " + peano(first.size()) + ")")) << list;
        EXPECT_FALSE(holds("length(" + list + ", " + peano(first.size() + 1) + ")")) << list;
        EXPECT_TRUE(holds("total(" + list + ", T), same(T, " + peano(sum) + ")")) << list;

        std::vector<size_t> sorted = first;
        std::sort(sorted.begin(), sorted.end());
        EXPECT_TRUE(holds("sort(" + list + ", S), same(S, " + peano_list(sorted) + ")")) << list;
        EXPECT_TRUE(holds("reverse(" + list + ", R), sort(R, S), same(S, " + peano_list(sorted) + ")")) << list;

        const size_t asked = random() % 6;
        const bool present = std::find(first.begin(), first.end(), asked) != first.end();
        EXPECT_EQ(holds("member(" + peano(asked) + ", " + list + ")"), present) << asked << " in " << list;

        const size_t position = random() % 7;
        const bool inside = position < first.size();
        EXPECT_EQ(holds("nth(" + peano(position) + ", " + list + ", _)"), inside) << position << " of " << list;

        std::vector<size_t> kept;
        for (size_t index = 0; index < first.size(); ++index) {
            const bool repeated = std::find(first.begin() + index + 1, first.end(), first[index]) != first.end();
            if (!repeated)
                kept.push_back(first[index]);
        }
        EXPECT_TRUE(holds("without_repeats(" + list + ", K), same(K, " + peano_list(kept) + ")")) << list;

        if (first.empty()) {
            EXPECT_FALSE(holds("largest(" + list + ", _)"));
            continue;
        }
        EXPECT_TRUE(holds("nth(" + peano(position % first.size()) + ", " + list + ", F), same(F, " +
                          peano(first[position % first.size()]) + ")"));
        EXPECT_TRUE(holds("largest(" + list + ", L), same(L, " + peano(sorted.back()) + ")")) << list;
    }
    EXPECT_TRUE(holds("?X, ?Y, ?Z, ?W"));
    EXPECT_EQ(binding_log.find(var_map.at("X")), nullptr);
}

// A call that goes hundreds of calls deep, each with a frame of its own, still gives the right answer, and the frames
// start over afterwards.
TEST_F(FunctionEvaluationIntegrationTest, ADeepComputationGivesTheRightAnswerAndLeavesNoFrames) {
    EXPECT_TRUE(holds("plus(" + peano(400) + ", " + peano(300) + ", S), same(S, " + peano(700) + ")"));
    EXPECT_TRUE(holds("times(" + peano(20) + ", " + peano(20) + ", P), same(P, " + peano(400) + ")"));
    EXPECT_FALSE(holds("times(" + peano(20) + ", " + peano(20) + ", " + peano(399) + ")"));
    EXPECT_TRUE(holds("less(" + peano(499) + ", " + peano(500) + "), !less(" + peano(500) + ", " + peano(500) + ")"));
    EXPECT_EQ(frames.peek(), k_first_guide_frame_offset);
    EXPECT_EQ(bind_map.count_bindings(), 0);
}

// The guard takes frames and binds their variables all the way down the goal. Whether it holds or not, none of that
// is left once the guide has been asked: the frames start over, and a variable of the first frame is unbound again.
TEST_F(FunctionEvaluationIntegrationTest, NothingAGuardBoundOrBumpedIsLeftOnceItsGuideHasBeenAsked) {
    const framed_expr first_variable{pool.make_var(0), k_first_guide_frame_offset};
    EXPECT_TRUE(guide_matches("p(T) | ground(T).", "p(f(a, g(b, [c, d, e]), h(i)))"));
    EXPECT_EQ(frames.peek(), k_first_guide_frame_offset);
    EXPECT_EQ(bind_map.whnf(first_variable), first_variable);
    EXPECT_FALSE(guide_matches("p(T) | ground(T).", "p(f(a, g(b, [c, d, X]), h(i)))"));
    EXPECT_EQ(frames.peek(), k_first_guide_frame_offset);
    EXPECT_EQ(bind_map.whnf(first_variable), first_variable);
    EXPECT_FALSE(guide_matches("p(A, B) | unified(A, B, R), ground(R).", "p(f(X, b), f(a, X))"));
    EXPECT_TRUE(guide_matches("p(A, B) | unified(A, B, R), ground(R).", "p(f(X, b), f(a, Y))"));
    EXPECT_EQ(frames.peek(), k_first_guide_frame_offset);
    EXPECT_EQ(bind_map.whnf(first_variable), first_variable);
    const framed_expr search_variable{pool.make_var(var_map.at("X")), k_search_frame};
    EXPECT_TRUE(guide_matches("p(A, B) | A = B, ground(A).", "p(f(X, b), f(a, Y))"));
    EXPECT_EQ(bind_map.whnf(search_variable), search_variable) << "X was bound to a while the guard was evaluated";
    EXPECT_EQ(bind_map.count_bindings(), 0);
    EXPECT_FALSE(guide_matches("p(A, B) | A = B, !ground(A).", "p(f(X, b), f(a, Y))"));
    EXPECT_EQ(bind_map.whnf(search_variable), search_variable);
    EXPECT_EQ(frames.peek(), k_first_guide_frame_offset);
    EXPECT_EQ(bind_map.whnf(first_variable), first_variable);
}
