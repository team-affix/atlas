// function_body_visitor: the conditions of a guard or the steps of a line → exprs, with ?X, !C, A = B, T =.. L and
// P := C as built-in functors, and the result of a line.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include "parser_fixture.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/function_body_visitor.hpp"

using ::testing::ElementsAre;

namespace {

struct FunctionBodyVisitorTest : ParserCoreFixture {
    // Reads the text with X and Y as variables 0 and 1 that have a value already.
    std::vector<const expr*> visit(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.functionBody();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        var_map = {{"X", var_seq.next()}, {"Y", var_seq.next()}};
        function_body_visitor bv{*pool, *pool, var_seq, var_map, functor_map, next_functor_id};
        return std::any_cast<std::vector<const expr*>>(bv.visitFunctionBody(ctx));
    }

    // Reads the text as the result of a line where X and Y have a value already.
    const expr* visit_result(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.functionResult();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        var_map = {{"X", var_seq.next()}, {"Y", var_seq.next()}};
        function_body_visitor bv{*pool, *pool, var_seq, var_map, functor_map, next_functor_id};
        return std::any_cast<const expr*>(bv.visitFunctionResult(ctx));
    }

    size_t syntax_errors(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        parser.removeErrorListeners();
        parser.functionBody();
        const bool read_to_the_end = tokens.LA(1) == antlr4::Token::EOF;
        return parser.getNumberOfSyntaxErrors() + (read_to_the_end ? 0 : 1);
    }

    const expr* call(const expr* pattern, const expr* called) {
        return pool->make_functor(k_call_functor_id, {pattern, called});
    }
    const expr* x() { return pool->make_var(0); }
    const expr* y() { return pool->make_var(1); }
    const expr* fun(const std::string& name, const std::vector<const expr*>& args) {
        return pool->make_functor(functor_map.at(name), args);
    }

    std::map<std::string, uint32_t> var_map;
};

}

TEST_F(FunctionBodyVisitorTest, ACallIsReadWithThePatternItsResultMustMatch) {
    const std::vector<const expr*> read = visit("yes := less(X, suc(Y)), suc(X) := done");
    const expr* less = fun("less", {x(), fun("suc", {y()})});
    const expr* done = fun("done", {});
    EXPECT_THAT(read, ElementsAre(call(fun("yes", {}), less), call(fun("suc", {x()}), done)));
}

TEST_F(FunctionBodyVisitorTest, ACallGivesTheNewVariablesOfItsPatternAValue) {
    const std::vector<const expr*> read = visit("pair(A, _) := split(X), R := plus(A, Y)");
    const expr* a = pool->make_var(2);
    const expr* split = fun("split", {x()});
    const expr* plus = fun("plus", {a, y()});
    EXPECT_THAT(read, ElementsAre(call(fun("pair", {a, pool->make_var(3)}), split), call(pool->make_var(4), plus)));
}

TEST_F(FunctionBodyVisitorTest, ACallAloneIsNoCondition) {
    EXPECT_EQ(syntax_errors("yes := less(X, Y)"), 0);
    EXPECT_GT(syntax_errors("less(X, Y)"), 0);
    EXPECT_GT(syntax_errors("?X, less(X, Y)"), 0);
    EXPECT_GT(syntax_errors("!less(X, Y)"), 0);
    EXPECT_GT(syntax_errors("yes := X"), 0);
    EXPECT_GT(syntax_errors("yes = less(X, Y), less(X, Y)"), 0);
}

TEST_F(FunctionBodyVisitorTest, AQuestionMarkAsksWhetherAnExprIsAVariable) {
    const std::vector<const expr*> read = visit("?X");
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_is_variable_functor_id, {x()})));
}

TEST_F(FunctionBodyVisitorTest, ABangNegatesTheConditionAfterIt) {
    const std::vector<const expr*> read = visit("!?X, !(yes := less(X, Y)), !!?Y");
    const expr* is_x = pool->make_functor(k_is_variable_functor_id, {x()});
    const expr* is_y = pool->make_functor(k_is_variable_functor_id, {y()});
    const expr* not_is_y = pool->make_functor(k_not_functor_id, {is_y});
    const expr* is_less = call(fun("yes", {}), fun("less", {x(), y()}));
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_not_functor_id, {is_x}),
                                  pool->make_functor(k_not_functor_id, {is_less}),
                                  pool->make_functor(k_not_functor_id, {not_is_y})));
}

TEST_F(FunctionBodyVisitorTest, ADecompositionGivesTheNewVariablesOfItsListAValue) {
    const std::vector<const expr*> read = visit("X =.. [F | Args], yes := all(Args), yes := same(F, Y)");
    const expr* f = pool->make_var(2);
    const expr* args = pool->make_var(3);
    const expr* list = pool->make_functor(k_cons_functor_id, {f, args});
    const expr* all = fun("all", {args});
    const expr* same = fun("same", {f, y()});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_decompose_functor_id, {x(), list}),
                                  call(fun("yes", {}), all), call(fun("yes", {}), same)));
}

TEST_F(FunctionBodyVisitorTest, EachUnderscoreInAListIsAVariableOfItsOwn) {
    const std::vector<const expr*> read = visit("X =.. [_, _]");
    const expr* nil = pool->make_functor(k_nil_functor_id, {});
    const expr* list = pool->make_functor(
        k_cons_functor_id, {pool->make_var(2), pool->make_functor(k_cons_functor_id, {pool->make_var(3), nil})});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_decompose_functor_id, {x(), list})));
}

TEST_F(FunctionBodyVisitorTest, ANegatedDecompositionMayBeWrittenInParentheses) {
    const std::vector<const expr*> read = visit("!(X =.. [suc | _])");
    const expr* list = pool->make_functor(k_cons_functor_id, {fun("suc", {}), pool->make_var(2)});
    const expr* decomposition = pool->make_functor(k_decompose_functor_id, {x(), list});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_not_functor_id, {decomposition})));
}

TEST_F(FunctionBodyVisitorTest, ANewVariableOnTheLeftOfADecompositionIsGivenAValueByItsList) {
    const std::vector<const expr*> read = visit("T =.. [pair, X, Y], yes := same(T, X)");
    const expr* built = pool->make_var(2);
    const expr* nil = pool->make_functor(k_nil_functor_id, {});
    const expr* args = pool->make_functor(k_cons_functor_id, {x(), pool->make_functor(k_cons_functor_id, {y(), nil})});
    const expr* list = pool->make_functor(k_cons_functor_id, {fun("pair", {}), args});
    const expr* same = fun("same", {built, x()});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_decompose_functor_id, {built, list}),
                                  call(fun("yes", {}), same)));
}

TEST_F(FunctionBodyVisitorTest, AnEqualsSignUnifiesItsTwoSidesAndEitherMayHaveNewVariables) {
    const std::vector<const expr*> read = visit("X = suc(N), pair(A, N) = Y, ?A");
    const expr* n = pool->make_var(2);
    const expr* a = pool->make_var(3);
    const expr* first = pool->make_functor(k_unify_functor_id, {x(), fun("suc", {n})});
    const expr* second = pool->make_functor(k_unify_functor_id, {fun("pair", {a, n}), y()});
    EXPECT_THAT(read, ElementsAre(first, second, pool->make_functor(k_is_variable_functor_id, {a})));
}

TEST_F(FunctionBodyVisitorTest, BothSidesOfADecompositionMayHaveNewVariables) {
    const std::vector<const expr*> read = visit("T =.. [pair, A], ?T, ?A");
    const expr* t = pool->make_var(2);
    const expr* a = pool->make_var(3);
    const expr* nil = pool->make_functor(k_nil_functor_id, {});
    const expr* list = pool->make_functor(
        k_cons_functor_id, {fun("pair", {}), pool->make_functor(k_cons_functor_id, {a, nil})});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_decompose_functor_id, {t, list}),
                                  pool->make_functor(k_is_variable_functor_id, {t}),
                                  pool->make_functor(k_is_variable_functor_id, {a})));
}

TEST_F(FunctionBodyVisitorTest, AVariableWithoutAValueIsRefusedWhereverItIsUsed) {
    EXPECT_THROW(visit("?Z"), std::runtime_error);
    EXPECT_THROW(visit("yes := less(X, Z)"), std::runtime_error);
    EXPECT_THROW(visit("yes := less(X, _)"), std::runtime_error);
    EXPECT_THROW(visit("R := less(X, R)"), std::runtime_error);
    EXPECT_THROW(visit("!(yes := less(Z, X))"), std::runtime_error);
}

TEST_F(FunctionBodyVisitorTest, WhatIsGivenAValueUnderANegationIsForgottenAfterIt) {
    EXPECT_THROW(visit("!(X =.. [F | _]), yes := same(F, Y)"), std::runtime_error);
    EXPECT_THROW(visit("!(R := less(X, Y)), yes := same(R, Y)"), std::runtime_error);
    EXPECT_THROW(visit("!(X = suc(N)), ?N"), std::runtime_error);
    EXPECT_NO_THROW(visit("!(X =.. [F | _]), Y =.. [F | _], yes := same(F, F)"));
}

TEST_F(FunctionBodyVisitorTest, AResultIsReadAsItIsWrittenAndIsNeverACall) {
    functor_map = {{"suc", 10}, {"pair", 11}};
    next_functor_id = 12;
    EXPECT_EQ(visit_result("pair(suc(X), Y)"), pool->make_functor(11, {pool->make_functor(10, {x()}), y()}));
}

TEST_F(FunctionBodyVisitorTest, AResultVariableWithoutAValueIsRefused) {
    EXPECT_THROW(visit_result("suc(Z)"), std::runtime_error);
    EXPECT_THROW(visit_result("_"), std::runtime_error);
}
