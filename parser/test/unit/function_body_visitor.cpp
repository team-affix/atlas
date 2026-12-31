// function_body_visitor: the conditions of a guard or body → exprs, with ?X, !C, A = B and T =.. L as built-in
// functors.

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

    const expr* x() { return pool->make_var(0); }
    const expr* y() { return pool->make_var(1); }
    const expr* fun(const std::string& name, const std::vector<const expr*>& args) {
        return pool->make_functor(functor_map.at(name), args);
    }

    std::map<std::string, uint32_t> var_map;
};

}

TEST_F(FunctionBodyVisitorTest, ACallIsReadAsItIsWritten) {
    const std::vector<const expr*> read = visit("less(X, suc(Y)), done");
    EXPECT_THAT(read, ElementsAre(fun("less", {x(), fun("suc", {y()})}), fun("done", {})));
}

TEST_F(FunctionBodyVisitorTest, AQuestionMarkAsksWhetherAnExprIsAVariable) {
    const std::vector<const expr*> read = visit("?X");
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_is_variable_functor_id, {x()})));
}

TEST_F(FunctionBodyVisitorTest, ABangNegatesTheConditionAfterIt) {
    const std::vector<const expr*> read = visit("!?X, !less(X, Y), !!?Y");
    const expr* is_x = pool->make_functor(k_is_variable_functor_id, {x()});
    const expr* is_y = pool->make_functor(k_is_variable_functor_id, {y()});
    const expr* not_is_y = pool->make_functor(k_not_functor_id, {is_y});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_not_functor_id, {is_x}),
                                  pool->make_functor(k_not_functor_id, {fun("less", {x(), y()})}),
                                  pool->make_functor(k_not_functor_id, {not_is_y})));
}

TEST_F(FunctionBodyVisitorTest, ADecompositionGivesTheNewVariablesOfItsListAValue) {
    const std::vector<const expr*> read = visit("X =.. [F | Args], all(Args), same(F, Y)");
    const expr* f = pool->make_var(2);
    const expr* args = pool->make_var(3);
    const expr* list = pool->make_functor(k_cons_functor_id, {f, args});
    EXPECT_THAT(read, ElementsAre(pool->make_functor(k_decompose_functor_id, {x(), list}), fun("all", {args}),
                                  fun("same", {f, y()})));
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

TEST_F(FunctionBodyVisitorTest, ACallMayBeGivenNewVariablesToHandSomethingBackThrough) {
    const std::vector<const expr*> read = visit("plus(X, Y, R), less(R, _), ?R");
    const expr* r = pool->make_var(2);
    EXPECT_THAT(read, ElementsAre(fun("plus", {x(), y(), r}), fun("less", {r, pool->make_var(3)}),
                                  pool->make_functor(k_is_variable_functor_id, {r})));
}

TEST_F(FunctionBodyVisitorTest, AskingAboutAVariableThatWasNotWrittenBeforeIsRefused) {
    EXPECT_THROW(visit("?Z"), std::runtime_error);
    EXPECT_THROW(visit("?f(X, Z)"), std::runtime_error);
    EXPECT_THROW(visit("!?Z"), std::runtime_error);
    EXPECT_NO_THROW(visit("less(X, Z), ?Z"));
}

TEST_F(FunctionBodyVisitorTest, AVariableFirstWrittenUnderANegationIsForgottenAfterIt) {
    EXPECT_THROW(visit("!(X =.. [F | _]), ?F"), std::runtime_error);
    EXPECT_THROW(visit("!plus(X, Y, R), ?R"), std::runtime_error);
    EXPECT_THROW(visit("!(X = suc(N)), ?N"), std::runtime_error);
    EXPECT_NO_THROW(visit("!(X =.. [F | _]), Y =.. [F | _], ?F"));
}
