// guides_visitor: a whole guide file → its guides, pushed in the order they are written.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include "parser_fixture.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/guides_visitor.hpp"
#include "value_objects/guide.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockPushGuide {
    MOCK_METHOD(void, push, (const guide&));
};

struct GuidesVisitorTest : ParserCoreFixture {
    void visit(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        guides_visitor gv{*pool, *pool, pushed, functor_map, next_functor_id};
        gv.visitGuides(parser.guides());
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0);
    }

    StrictMock<MockPushGuide> pushed;
};

}

TEST_F(GuidesVisitorTest, AnEmptyFileHasNoGuides) {
    visit("% nothing here\n");
}

TEST_F(GuidesVisitorTest, GuidesArePushedInOrderEachWithVariablesOfItsOwn) {
    functor_map = {{"p", 10}, {"q", 11}};
    const expr* x = pool->make_var(0);
    const guide first{.goal = pool->make_functor(11, {x}), .companions = {}, .guard = {}, .var_count = 1};
    const guide second{
        .goal = pool->make_functor(10, {x}), .companions = {pool->make_functor(11, {x})}, .guard = {}, .var_count = 1};
    InSequence sequence;
    EXPECT_CALL(pushed, push(first));
    EXPECT_CALL(pushed, push(second));
    visit("q(A). p(B) & q(B).");
}
