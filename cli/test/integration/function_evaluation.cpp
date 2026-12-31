// Integration: function files read by the parser and evaluated by the real function_evaluator, pattern_matcher,
// identical_expr_checker, pattern_variable_binder and overlay bind map, over the bindings of a search.
//
// The contract checked here: a function only looks. It tells variables from functors under the search's bindings,
// takes a functor of any name apart, commits to the first line whose guard holds, gives back what that line's steps
// computed, and never binds a variable of the search.

#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/frame_bump_allocator.hpp"
#include "infrastructure/function_evaluator.hpp"
#include "infrastructure/function_store.hpp"
#include "infrastructure/functor_names.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/identical_expr_checker.hpp"
#include "infrastructure/non_backtracking_var_sequencer.hpp"
#include "infrastructure/pattern_matcher.hpp"
#include "infrastructure/pattern_variable_binder.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "infrastructure/unifier.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/expr_visitor.hpp"
#include "parser/hpp/function_body_visitor.hpp"
#include "parser/hpp/functions_visitor.hpp"

namespace {

struct FunctionEvaluationIntegrationTest : public ::testing::Test {
    using binding_log_t   = pns_binding_log<globalizer>;
    using bind_map_t      = pns_overlay_bind_map<globalizer, binding_log_t>;
    using checker_t       = identical_expr_checker<bind_map_t, globalizer>;
    using matcher_t       = pattern_matcher<bind_map_t, checker_t>;
    using binder_t        = pattern_variable_binder<globalizer, bind_map_t>;
    using evaluator_t     = function_evaluator<function_store, matcher_t, frame_bump_allocator, binder_t, bind_map_t,
                                               expr_pool>;

    static constexpr uint32_t k_search_frame = 0;

    FunctionEvaluationIntegrationTest() {
        load(R"(
            known(T) | !?T -> yes.

            same(X, X) -> yes.

            ground(T) | T =.. [_ | Args] => R := all_ground(Args) -> R.
            all_ground([]) -> yes.
            all_ground([T | Ts]) | yes := ground(T) => R := all_ground(Ts) -> R.

            occurs(X, X) -> yes.
            occurs(X, T) | T =.. [_ | Args] => R := occurs_any(X, Args) -> R.
            occurs_any(X, [T | _]) | yes := occurs(X, T) -> yes.
            occurs_any(X, [_ | Ts]) => R := occurs_any(X, Ts) -> R.

            apart(A, B) | A =.. [F | As], B =.. [G | Bs] => R := functors_apart(F, As, G, Bs) -> R.
            functors_apart(F, As, F, Bs) => R := any_apart(As, Bs) -> R.
            functors_apart(_, _, _, _) -> yes.
            any_apart([A | _], [B | _]) | yes := apart(A, B) -> yes.
            any_apart([_ | As], [_ | Bs]) => R := any_apart(As, Bs) -> R.
            any_apart([], [_ | _]) -> yes.
            any_apart([_ | _], []) -> yes.

            less(zero, suc(_)) -> yes.
            less(suc(X), suc(Y)) => R := less(X, Y) -> R.

            min(X, Y) | yes := less(X, Y) -> X.
            min(X, Y) -> Y.

            plus(zero, Y) -> Y.
            plus(suc(X), Y) => R := plus(X, Y) -> suc(R).

            times(zero, _) -> zero.
            times(suc(X), Y) => P := times(X, Y), R := plus(Y, P) -> R.

            split([A, B]) -> pair(A, B).

            is_suc(T) | T =.. [suc | _] -> yes.
            not_suc(T) | !(T =.. [suc | _]) -> yes.
            same_name(A, B) | A =.. [F | _], B =.. [F | _] -> yes.
            binary(T) | T =.. [_, _, _] -> yes.
            constant(T) | T =.. [_] -> yes.

            first_known([T | _]) | yes := known(T) => R := is_suc(T) -> R.
            first_known([_ | Ts]) => R := first_known(Ts) -> R.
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

    globalizer globalize;
    expr_pool pool;
    expr_pool built_pool;
    non_backtracking_var_sequencer var_seq{4};
    std::map<std::string, uint32_t> var_map{{"X", 0}, {"Y", 1}, {"Z", 2}, {"W", 3}};
    std::map<std::string, uint32_t> functor_map;
    uint32_t next_functor_id{k_first_user_functor_id};
    function_store functions;
    binding_log_t binding_log{globalize};
    bind_map_t bind_map{globalize, binding_log};
    checker_t checker{bind_map, globalize};
    matcher_t matcher{bind_map, checker};
    binder_t binder{globalize, bind_map};
    frame_bump_allocator frames{k_first_guide_frame_offset};
    evaluator_t evaluator{functions, matcher, frames, binder, bind_map, built_pool};
};

}

TEST_F(FunctionEvaluationIntegrationTest, AVariableIsToldFromAFunctorUnderTheSearchsBindings) {
    EXPECT_TRUE(holds("?X"));
    EXPECT_FALSE(holds("yes := known(X)"));
    EXPECT_TRUE(holds("yes := known(suc(X))"));
    bind("X", "suc(Y)");
    EXPECT_FALSE(holds("?X"));
    EXPECT_TRUE(holds("yes := known(X)"));
    EXPECT_TRUE(holds("?Y"));
}

TEST_F(FunctionEvaluationIntegrationTest, AChainOfBoundVariablesIsFollowedToItsEnd) {
    bind("Y", "X");
    bind("Z", "Y");
    EXPECT_TRUE(holds("?Z"));
    EXPECT_TRUE(holds("yes := same(Z, X)"));
    bind("X", "zero");
    EXPECT_TRUE(holds("yes := known(Z)"));
    EXPECT_TRUE(holds("yes := same(Z, zero)"));
}

TEST_F(FunctionEvaluationIntegrationTest, ARepeatedVariableAsksWhetherTwoExprsAreTheSameNow) {
    EXPECT_TRUE(holds("yes := same(X, X)"));
    EXPECT_FALSE(holds("yes := same(X, Y)"));
    EXPECT_TRUE(holds("!(yes := same(X, Y))"));
    EXPECT_TRUE(holds("yes := same(f(X, g(Y)), f(X, g(Y)))"));
    EXPECT_FALSE(holds("yes := same(f(X, g(Y)), f(X, g(Z)))"));
    bind("Z", "Y");
    EXPECT_TRUE(holds("yes := same(f(X, g(Y)), f(X, g(Z)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AFunctorOfAnyNameAndSizeIsTakenApart) {
    EXPECT_TRUE(holds("yes := ground(zero)"));
    EXPECT_TRUE(holds("yes := ground(f(a, g(b, c), [d, e]))"));
    EXPECT_FALSE(holds("yes := ground(X)"));
    EXPECT_FALSE(holds("yes := ground(f(a, g(b, X)))"));
    EXPECT_FALSE(holds("yes := ground([a, b | X])"));
    bind("X", "[c]");
    EXPECT_TRUE(holds("yes := ground([a, b | X])"));
    EXPECT_TRUE(holds("yes := ground(f(a, g(b, X)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AGuardThatFailsLeavesTheCallToTheNextLine) {
    EXPECT_TRUE(holds("yes := occurs(X, X)"));
    EXPECT_TRUE(holds("yes := occurs(X, f(a, g(X)))"));
    EXPECT_TRUE(holds("yes := occurs(X, f(g(X), a))"));
    EXPECT_FALSE(holds("yes := occurs(X, f(a, g(Y)))"));
    EXPECT_FALSE(holds("yes := occurs(X, a)"));
    EXPECT_FALSE(holds("yes := occurs(X, Y)"));
    EXPECT_TRUE(holds("yes := occurs(g(X), f(a, g(X)))"));
    bind("Y", "h(X)");
    EXPECT_TRUE(holds("yes := occurs(X, f(a, g(Y)))"));
}

TEST_F(FunctionEvaluationIntegrationTest, AGuardThatHoldsDecidesTheCallEvenIfAStepFails) {
    EXPECT_TRUE(holds("yes := first_known([X, Y, suc(zero), zero])"));
    EXPECT_FALSE(holds("yes := first_known([X, zero, suc(zero)])")) << "zero is the first known one, and it is no suc";
    EXPECT_FALSE(holds("yes := first_known([X, Y])"));
}

TEST_F(FunctionEvaluationIntegrationTest, ACallGivesTheResultOfTheLineThatDecidedIt) {
    EXPECT_TRUE(holds("suc(zero) := min(suc(zero), suc(suc(zero)))"));
    EXPECT_TRUE(holds("suc(zero) := min(suc(suc(zero)), suc(zero))"));
    EXPECT_FALSE(holds("suc(suc(zero)) := min(suc(zero), suc(suc(zero)))"));
    EXPECT_TRUE(holds("M := min(suc(zero), zero), yes := same(M, zero)"));
}

TEST_F(FunctionEvaluationIntegrationTest, StepsComputeWithTheResultsOfOtherCalls) {
    EXPECT_TRUE(holds("suc(suc(suc(zero))) := plus(suc(zero), suc(suc(zero)))"));
    EXPECT_FALSE(holds("suc(suc(zero)) := plus(suc(zero), suc(suc(zero)))"));
    EXPECT_TRUE(holds("Six := times(suc(suc(zero)), suc(suc(suc(zero)))), "
                      "yes := same(Six, suc(suc(suc(suc(suc(suc(zero)))))))"));
    EXPECT_TRUE(holds("A := times(suc(suc(zero)), suc(suc(suc(zero)))), "
                      "B := times(suc(suc(suc(zero))), suc(suc(zero))), yes := same(A, B)"));
    EXPECT_TRUE(holds("P := plus(suc(zero), zero), Q := plus(P, P), yes := less(P, Q)"));
}

TEST_F(FunctionEvaluationIntegrationTest, AResultIsBuiltOverTheSearchsExprsWithoutBindingThem) {
    EXPECT_TRUE(holds("suc(R) := plus(suc(zero), X), yes := same(R, X)"));
    bind("X", "suc(Y)");
    EXPECT_TRUE(holds("suc(suc(R)) := plus(suc(zero), X), yes := same(R, Y)"));
    EXPECT_TRUE(holds("?Y"));
}

TEST_F(FunctionEvaluationIntegrationTest, APatternTakesAResultApartAndComparesWhatAlreadyHasAValue) {
    EXPECT_TRUE(holds("pair(A, B) := split([zero, suc(zero)]), yes := less(A, B)"));
    EXPECT_FALSE(holds("triple(A, B) := split([zero, suc(zero)])"));
    EXPECT_TRUE(holds("pair(A, A) := split([X, X])"));
    EXPECT_FALSE(holds("pair(A, A) := split([X, Y])"));
    EXPECT_TRUE(holds("A := plus(zero, X), pair(A, _) := split([X, Y])"));
    EXPECT_FALSE(holds("A := plus(zero, Y), pair(A, _) := split([X, Y])"));
    EXPECT_FALSE(holds("pair(A, B) := split([zero])")) << "no line of split matches, so it gives nothing";
}

TEST_F(FunctionEvaluationIntegrationTest, AMatchNeverBindsAVariableOfTheSearch) {
    EXPECT_FALSE(holds("yes := less(X, suc(zero))")) << "a rule would answer X = zero; a function only looks";
    EXPECT_TRUE(holds("!(yes := less(X, suc(zero)))"));
    EXPECT_TRUE(holds("yes := less(zero, suc(X))"));
    EXPECT_TRUE(holds("yes := less(suc(zero), suc(suc(X)))"));
    EXPECT_FALSE(holds("yes := less(suc(zero), suc(X))"));
    EXPECT_TRUE(holds("?X")) << "X is still unbound after all of that";
    EXPECT_EQ(binding_log.find(var_map.at("X")), nullptr);
}

TEST_F(FunctionEvaluationIntegrationTest, ADecompositionComparesWhatAlreadyHasAValueAndBindsTheRest) {
    EXPECT_TRUE(holds("yes := is_suc(suc(X))"));
    EXPECT_FALSE(holds("yes := is_suc(zero)"));
    EXPECT_FALSE(holds("yes := is_suc(X)"));
    EXPECT_FALSE(holds("yes := not_suc(suc(X))"));
    EXPECT_TRUE(holds("yes := not_suc(zero)"));
    EXPECT_TRUE(holds("yes := not_suc(X)"));
    EXPECT_TRUE(holds("yes := same_name(f(a), f(b, c))"));
    EXPECT_FALSE(holds("yes := same_name(f(a), g(a))"));
    EXPECT_FALSE(holds("yes := same_name(f(a), X)"));
    EXPECT_TRUE(holds("yes := binary(f(X, Y))"));
    EXPECT_FALSE(holds("yes := binary(f(X))"));
    EXPECT_FALSE(holds("yes := binary(f(X, Y, Z))"));
    EXPECT_TRUE(holds("yes := constant(zero)"));
    EXPECT_TRUE(holds("yes := constant([])"));
    EXPECT_FALSE(holds("yes := constant(suc(zero))"));
    bind("X", "suc(Y)");
    EXPECT_TRUE(holds("yes := is_suc(X)"));
    EXPECT_TRUE(holds("yes := same_name(X, suc(zero))"));
}

TEST_F(FunctionEvaluationIntegrationTest, ACallOfAFunctionNobodyWroteGivesNothing) {
    EXPECT_FALSE(holds("yes := nobody_wrote_this(X)"));
    EXPECT_TRUE(holds("!(yes := nobody_wrote_this(X))"));
    EXPECT_FALSE(holds("yes := same(X)")) << "same takes two arguments";
}

TEST_F(FunctionEvaluationIntegrationTest, ExprsThatAreApartNeverUnify) {
    EXPECT_FALSE(holds("yes := apart(X, zero)"));
    EXPECT_FALSE(holds("yes := apart(suc(X), suc(Y))"));
    EXPECT_FALSE(holds("yes := apart(f(X), f(X))"));
    EXPECT_TRUE(holds("yes := apart(suc(X), zero)"));
    EXPECT_TRUE(holds("yes := apart(f(a), f(a, b))"));
    EXPECT_TRUE(holds("yes := apart(f(X, a), f(Y, b))"));
    EXPECT_FALSE(holds("yes := apart(X, suc(X))")) << "these never unify either, but apart does not look that far";

    // Random exprs: whenever apart holds, the real unifier must fail, and same holds exactly for one and the same expr.
    const std::vector<const expr*> leaves{read("X"), read("Y"), read("Z"), read("a"), read("b")};
    read("f(g(a), a)");
    const uint32_t unary = functor_map.at("g");
    const uint32_t binary = functor_map.at("f");
    const uint32_t apart = functor_map.at("apart");
    const uint32_t same = functor_map.at("same");
    const expr* yes = read("yes");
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
        const expr* asked_same = pool.make_functor(k_call_functor_id, {yes, pool.make_functor(same, {left, right})});
        const expr* asked_apart = pool.make_functor(k_call_functor_id, {yes, pool.make_functor(apart, {left, right})});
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
        dbuct_bind_map<globalizer> scratch{globalize};
        unifier<globalizer, dbuct_bind_map<globalizer>> real_unifier{globalize, &scratch};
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
