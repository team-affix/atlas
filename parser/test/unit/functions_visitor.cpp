// functions_visitor: a whole function file → its lines, pushed in the order they are written.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include "parser_fixture.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/functions_visitor.hpp"
#include "value_objects/function_case.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockPushFunctionCase {
    MOCK_METHOD(void, push, (const function_case&));
};

struct FunctionsVisitorTest : ParserCoreFixture {
    void visit(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.functions();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        functions_visitor fv{*pool, *pool, pushed, functor_map, next_functor_id};
        fv.visitFunctions(ctx);
    }

    StrictMock<MockPushFunctionCase> pushed;
};

}

TEST_F(FunctionsVisitorTest, AnEmptyFilePushesNothing) {
    visit("% nothing here\n");
}

TEST_F(FunctionsVisitorTest, LinesArePushedInOrderEachWithItsOwnVariables) {
    functor_map = {{"same", 10}, {"known", 11}, {"yes", 12}};
    next_functor_id = 13;
    const expr* x = pool->make_var(0);
    const expr* is_variable = pool->make_functor(k_is_variable_functor_id, {x});
    const expr* yes = pool->make_functor(12, {});
    InSequence in_order;
    EXPECT_CALL(pushed, push(function_case{.head = pool->make_functor(10, {x, x}), .guard = {}, .steps = {},
                                           .result = yes, .var_count = 1}));
    EXPECT_CALL(pushed, push(function_case{.head = pool->make_functor(11, {x}),
                                           .guard = {pool->make_functor(k_not_functor_id, {is_variable})},
                                           .steps = {}, .result = yes, .var_count = 1}));
    visit("same(X, X) -> yes.\nknown(T) | !?T -> yes.");
}
