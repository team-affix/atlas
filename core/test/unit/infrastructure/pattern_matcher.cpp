#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pattern_matcher.hpp"

using ::testing::_;
using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;
using ::testing::StrictMock;

namespace {

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr));
};

struct MockIdentical {
    MOCK_METHOD(bool, identical, (framed_expr, framed_expr), (const));
};

struct PatternMatcherTest : public ::testing::Test {
    PatternMatcherTest() { ON_CALL(bindings, whnf(_)).WillByDefault(ReturnArg<0>()); }

    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr zero{expr::functor{2, {}}};
    expr suc_x{expr::functor{3, {&x}}};
    expr suc_zero{expr::functor{3, {&zero}}};
    expr suc_two_args{expr::functor{3, {&zero, &zero}}};
    expr add_x_y{expr::functor{4, {&x, &y}}};
    expr add_x_x{expr::functor{4, {&x, &x}}};
    expr add_zero_suc_zero{expr::functor{4, {&zero, &suc_zero}}};
    std::vector<std::optional<framed_expr>> matched{std::nullopt, std::nullopt};
    NiceMock<MockWhnf> bindings;
    StrictMock<MockIdentical> identical;
    pattern_matcher<NiceMock<MockWhnf>, StrictMock<MockIdentical>> matcher{bindings, identical};
};

}

TEST_F(PatternMatcherTest, APatternVariableStandsForWhateverIsThereWithoutLookingAtIt) {
    EXPECT_CALL(bindings, whnf(_)).Times(0);
    EXPECT_TRUE(matcher.try_match(&x, {&y, 7}, matched));
    EXPECT_THAT(matched, ElementsAre(framed_expr{&y, 7}, std::nullopt));
}

// Unification would bind the goal's variable here. Matching must not.
TEST_F(PatternMatcherTest, AnUnboundVariableDoesNotMatchAFunctor) {
    EXPECT_FALSE(matcher.try_match(&zero, {&y, 7}, matched));
}

TEST_F(PatternMatcherTest, AnotherFunctorOrArityDoesNotMatch) {
    EXPECT_FALSE(matcher.try_match(&zero, {&suc_zero, 7}, matched));
    EXPECT_FALSE(matcher.try_match(&suc_x, {&suc_two_args, 7}, matched));
}

TEST_F(PatternMatcherTest, ArgumentsMustMatchToo) {
    EXPECT_TRUE(matcher.try_match(&suc_zero, {&suc_zero, 7}, matched));
    EXPECT_FALSE(matcher.try_match(&suc_zero, {&suc_x, 7}, matched));
}

TEST_F(PatternMatcherTest, EachVariableStandsForTheArgumentInItsPlace) {
    EXPECT_TRUE(matcher.try_match(&add_x_y, {&add_zero_suc_zero, 7}, matched));
    EXPECT_THAT(matched, ElementsAre(framed_expr{&zero, 7}, framed_expr{&suc_zero, 7}));
}

TEST_F(PatternMatcherTest, ABoundVariableMatchesAsWhatItIsBoundToInThatFrame) {
    EXPECT_CALL(bindings, whnf(framed_expr{&y, 7})).WillOnce(Return(framed_expr{&suc_x, 9}));
    EXPECT_TRUE(matcher.try_match(&suc_x, {&y, 7}, matched));
    EXPECT_THAT(matched, ElementsAre(framed_expr{&x, 9}, std::nullopt));
}

TEST_F(PatternMatcherTest, ARepeatedVariableMustStandForTheSameTerm) {
    EXPECT_CALL(identical, identical(framed_expr{&zero, 7}, framed_expr{&suc_zero, 7}))
        .WillOnce(Return(false))
        .WillOnce(Return(true));
    EXPECT_FALSE(matcher.try_match(&add_x_x, {&add_zero_suc_zero, 7}, matched));
    matched = {std::nullopt, std::nullopt};
    EXPECT_TRUE(matcher.try_match(&add_x_x, {&add_zero_suc_zero, 7}, matched));
}

TEST_F(PatternMatcherTest, AVariableFilledInByAnEarlierPatternIsCompared) {
    matched = {framed_expr{&zero, 3}, std::nullopt};
    EXPECT_CALL(identical, identical(framed_expr{&zero, 3}, framed_expr{&y, 7})).WillOnce(Return(false));
    EXPECT_FALSE(matcher.try_match(&x, {&y, 7}, matched));
}
