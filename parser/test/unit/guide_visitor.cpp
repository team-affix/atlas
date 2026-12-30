// guide_visitor: one line of a guide file → guide{goal, companions}, with its variables numbered from zero.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include "parser_fixture.hpp"
#include "parser/generated/CHCLexer.h"
#include "parser/generated/CHCParser.h"
#include "parser/hpp/guide_visitor.hpp"
#include "value_objects/guide.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct GuideVisitorTest : ParserCoreFixture {
    guide visit(const std::string& text) {
        antlr4::ANTLRInputStream stream(text);
        CHCLexer lexer(&stream);
        antlr4::CommonTokenStream tokens(&lexer);
        CHCParser parser(&tokens);
        auto* ctx = parser.guide();
        EXPECT_EQ(parser.getNumberOfSyntaxErrors(), 0) << text;
        guide_visitor gv{*pool, *pool, functor_map, next_functor_id};
        return std::any_cast<guide>(gv.visitGuide(ctx));
    }
};

}

TEST_F(GuideVisitorTest, AGoalAloneHasNoCompanions) {
    const guide read = visit("add(X, Y, X).");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    EXPECT_EQ(read.goal, pool->make_functor(functor_map.at("add"), {x, y, x}));
    EXPECT_THAT(read.companions, IsEmpty());
    EXPECT_EQ(read.var_count, 2);
}

TEST_F(GuideVisitorTest, CompanionsShareTheGoalsVariables) {
    const guide read = visit("p(X) | q(X, Y), r(Y).");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    EXPECT_EQ(read.goal, pool->make_functor(functor_map.at("p"), {x}));
    EXPECT_THAT(read.companions, ElementsAre(pool->make_functor(functor_map.at("q"), {x, y}),
                                             pool->make_functor(functor_map.at("r"), {y})));
    EXPECT_EQ(read.var_count, 2);
}

TEST_F(GuideVisitorTest, EachUnderscoreIsAVariableOfItsOwn) {
    const guide read = visit("p(_, _).");
    EXPECT_EQ(read.goal, pool->make_functor(functor_map.at("p"), {pool->make_var(0), pool->make_var(1)}));
    EXPECT_EQ(read.var_count, 2);
}

TEST_F(GuideVisitorTest, TheBarOfAListIsNotTheBarOfAGuide) {
    const guide read = visit("p([H|T]) | q(H).");
    const expr* head = pool->make_var(0);
    const expr* tail = pool->make_var(1);
    const expr* list = pool->make_functor(k_cons_functor_id, {head, tail});
    EXPECT_EQ(read.goal, pool->make_functor(functor_map.at("p"), {list}));
    EXPECT_THAT(read.companions, ElementsAre(pool->make_functor(functor_map.at("q"), {head})));
}
