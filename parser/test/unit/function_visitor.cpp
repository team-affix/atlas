// function_visitor: one line of a function file → function_case{head, guard, steps, result}, its variables numbered
// from zero.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdexcept>
#include <string>
#include "parser_fixture.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/function_visitor.hpp"
#include "value_objects/function_case.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct FunctionVisitorTest : ParserCoreFixture {
    size_t syntax_errors(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        parser.removeErrorListeners();
        parser.functions();
        return parser.getNumberOfSyntaxErrors();
    }

    function_case visit(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.function();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        function_visitor fv{*pool, *pool, functor_map, next_functor_id};
        return std::any_cast<function_case>(fv.visitFunction(ctx));
    }

    const expr* call(const expr* pattern, const expr* called) {
        return pool->make_functor(k_call_functor_id, {pattern, called});
    }
    const expr* fun(const std::string& name, const std::vector<const expr*>& args) {
        return pool->make_functor(functor_map.at(name), args);
    }
};

}

TEST_F(FunctionVisitorTest, AHeadAndAResultAloneHaveNoGuardAndNoSteps) {
    const function_case read = visit("less(zero, suc(_)) -> yes.");
    EXPECT_EQ(read.head, fun("less", {fun("zero", {}), fun("suc", {pool->make_var(0)})}));
    EXPECT_THAT(read.guard, IsEmpty());
    EXPECT_THAT(read.steps, IsEmpty());
    EXPECT_EQ(read.result, fun("yes", {}));
    EXPECT_EQ(read.var_count, 1);
}

TEST_F(FunctionVisitorTest, WhatFollowsTheArrowAreTheSteps) {
    const function_case read = visit("plus(suc(X), Y) => R := plus(X, Y) -> suc(R).");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    const expr* r = pool->make_var(2);
    const expr* plus = fun("plus", {x, y});
    EXPECT_EQ(read.head, fun("plus", {fun("suc", {x}), y}));
    EXPECT_THAT(read.guard, IsEmpty());
    EXPECT_THAT(read.steps, ElementsAre(call(r, plus)));
    EXPECT_EQ(read.result, fun("suc", {r}));
    EXPECT_EQ(read.var_count, 3);
}

TEST_F(FunctionVisitorTest, WhatFollowsTheBarIsTheGuard) {
    const function_case read = visit("occurs_any(X, [T | _]) | yes := occurs(X, T) -> yes.");
    const expr* occurs = fun("occurs", {pool->make_var(0), pool->make_var(1)});
    EXPECT_THAT(read.guard, ElementsAre(call(fun("yes", {}), occurs)));
    EXPECT_THAT(read.steps, IsEmpty());
    EXPECT_EQ(read.result, fun("yes", {}));
    EXPECT_EQ(read.var_count, 3);
}

TEST_F(FunctionVisitorTest, ALineMayHaveAGuardAndStepsBeforeItsResult) {
    const function_case read = visit("twice_min(X, Y) | yes := less(X, Y) => R := plus(X, X) -> R.");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    const expr* r = pool->make_var(2);
    const expr* less = fun("less", {x, y});
    const expr* plus = fun("plus", {x, x});
    EXPECT_THAT(read.guard, ElementsAre(call(fun("yes", {}), less)));
    EXPECT_THAT(read.steps, ElementsAre(call(r, plus)));
    EXPECT_EQ(read.result, r);
}

TEST_F(FunctionVisitorTest, WhatTheGuardGivesAValueTheStepsAndTheResultMayUse) {
    const function_case read = visit("ground(T) | T =.. [F | Args] => R := all_ground(Args) -> done(F, R).");
    const expr* all_ground = fun("all_ground", {pool->make_var(2)});
    EXPECT_THAT(read.steps, ElementsAre(call(pool->make_var(3), all_ground)));
    EXPECT_EQ(read.result, fun("done", {pool->make_var(1), pool->make_var(3)}));
    EXPECT_EQ(read.var_count, 4);
}

TEST_F(FunctionVisitorTest, AVariableNothingGivesAValueIsRefused) {
    EXPECT_THROW(visit("f(X) => R := g(Y) -> R."), std::runtime_error);
    EXPECT_THROW(visit("f(X) | ?Y -> X."), std::runtime_error);
    EXPECT_THROW(visit("f(X) -> Y."), std::runtime_error);
    EXPECT_THROW(visit("f(X) -> _."), std::runtime_error);
}

TEST_F(FunctionVisitorTest, ALineMustHaveAFunctorHeadAndAResultAndIsNoRuleOrGuide) {
    EXPECT_EQ(syntax_errors("less(zero, suc(_)) -> yes. less(suc(X), suc(Y)) => R := less(X, Y) -> R."), 0);
    EXPECT_GT(syntax_errors("less(zero, suc(_))."), 0);
    EXPECT_GT(syntax_errors("f(X) => R := g(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) | ?X."), 0);
    EXPECT_GT(syntax_errors("X -> f(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) :- g(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) & g(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) => -> X."), 0);
    EXPECT_GT(syntax_errors("f(X) => ?X | ?X -> X."), 0);
    EXPECT_GT(syntax_errors("f(X) -> X => ?X."), 0);
    EXPECT_GT(syntax_errors("f(X) -> X, X."), 0);
}
