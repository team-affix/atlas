// function_visitor: one line of a function file → function_case{head, guard, body}, its variables numbered from zero.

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

    const expr* fun(const std::string& name, const std::vector<const expr*>& args) {
        return pool->make_functor(functor_map.at(name), args);
    }
};

}

TEST_F(FunctionVisitorTest, AHeadAloneHasNoGuardAndNoBody) {
    const function_case read = visit("less(zero, suc(_)).");
    EXPECT_EQ(read.head, fun("less", {fun("zero", {}), fun("suc", {pool->make_var(0)})}));
    EXPECT_THAT(read.guard, IsEmpty());
    EXPECT_THAT(read.body, IsEmpty());
    EXPECT_EQ(read.var_count, 1);
}

TEST_F(FunctionVisitorTest, WhatFollowsTheArrowIsTheBody) {
    const function_case read = visit("less(suc(X), suc(Y)) => less(X, Y).");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    EXPECT_EQ(read.head, fun("less", {fun("suc", {x}), fun("suc", {y})}));
    EXPECT_THAT(read.guard, IsEmpty());
    EXPECT_THAT(read.body, ElementsAre(fun("less", {x, y})));
    EXPECT_EQ(read.var_count, 2);
}

TEST_F(FunctionVisitorTest, WhatFollowsTheBarIsTheGuard) {
    const function_case read = visit("occurs_any(X, [T | _]) | occurs(X, T).");
    EXPECT_THAT(read.guard, ElementsAre(fun("occurs", {pool->make_var(0), pool->make_var(1)})));
    EXPECT_THAT(read.body, IsEmpty());
    EXPECT_EQ(read.var_count, 3);
}

TEST_F(FunctionVisitorTest, ALineMayHaveBothAGuardAndABody) {
    const function_case read = visit("min(X, Y, M) | less(X, Y) => same(M, X).");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    const expr* m = pool->make_var(2);
    EXPECT_THAT(read.guard, ElementsAre(fun("less", {x, y})));
    EXPECT_THAT(read.body, ElementsAre(fun("same", {m, x})));
}

TEST_F(FunctionVisitorTest, WhatADecompositionInTheGuardGivesAValueTheBodyMayUse) {
    const function_case read = visit("ground(T) | T =.. [_ | Args] => all_ground(Args).");
    EXPECT_THAT(read.body, ElementsAre(fun("all_ground", {pool->make_var(2)})));
    EXPECT_EQ(read.var_count, 3);
}

TEST_F(FunctionVisitorTest, AskingAboutAVariableThatWasNotWrittenBeforeIsRefused) {
    EXPECT_THROW(visit("f(X) | ?Y."), std::runtime_error);
    EXPECT_THROW(visit("f(X) => ?Y, g(Y)."), std::runtime_error);
    EXPECT_NO_THROW(visit("f(X) => g(Y), ?Y."));
}

TEST_F(FunctionVisitorTest, AHeadMustBeAFunctorAndALineIsNoRuleOrGuide) {
    EXPECT_EQ(syntax_errors("less(zero, suc(_)). less(suc(X), suc(Y)) => less(X, Y)."), 0);
    EXPECT_GT(syntax_errors("X => f(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) :- g(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) & g(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) => ."), 0);
    EXPECT_GT(syntax_errors("f(X) => g(X) | h(X)."), 0);
    EXPECT_GT(syntax_errors("f(X) -> X."), 0);
    EXPECT_GT(syntax_errors("f(X) => R := g(X)."), 0);
}
