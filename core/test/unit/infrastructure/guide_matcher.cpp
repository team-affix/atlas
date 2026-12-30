#include <set>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_matcher.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Eq;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::SetArgReferee;

namespace {

using matched_t = std::vector<std::optional<framed_expr>>;

struct MockListActiveGoals {
    MOCK_METHOD(const std::set<const goal_lineage*>&, list_active_goals, (), (const));
};

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockTryMatch {
    MOCK_METHOD(bool, try_match, (const expr*, framed_expr, matched_t&), (const));
};

struct GuideMatcherTest : public ::testing::Test {
    GuideMatcherTest() {
        ON_CALL(goals, list_active_goals()).WillByDefault(ReturnRef(listed));
        ON_CALL(exprs, get(&goal_a)).WillByDefault(Return(expr_a));
        ON_CALL(exprs, get(&goal_b)).WillByDefault(Return(expr_b));
        ON_CALL(exprs, get(&goal_c)).WillByDefault(Return(expr_c));
        ON_CALL(patterns, try_match(_, _, _)).WillByDefault(Return(false));
    }

    // The pattern matches the term if the variables stand for before, and leaves them standing for after.
    void match(const expr* pattern, framed_expr term, const matched_t& before, const matched_t& after) {
        ON_CALL(patterns, try_match(pattern, term, Eq(before)))
            .WillByDefault(DoAll(SetArgReferee<2>(after), Return(true)));
    }

    goal_lineage goal_a{.parent = nullptr, .idx = 0};
    goal_lineage goal_b{.parent = nullptr, .idx = 1};
    goal_lineage goal_c{.parent = nullptr, .idx = 2};
    std::set<const goal_lineage*> listed{&goal_a, &goal_b, &goal_c};
    expr shape{expr::functor{5, {}}};
    expr pattern_0{expr::functor{6, {}}};
    expr pattern_1{expr::functor{7, {}}};
    expr pattern_2{expr::functor{8, {}}};
    framed_expr expr_a{&shape, 10};
    framed_expr expr_b{&shape, 20};
    framed_expr expr_c{&shape, 30};
    matched_t none{std::nullopt};
    matched_t filled_a{expr_a};
    matched_t filled_b{expr_b};
    matched_t filled_c{expr_c};
    guide alone{.goal = &pattern_0, .companions = {}, .var_count = 1};
    guide with_one{.goal = &pattern_0, .companions = {&pattern_1}, .var_count = 1};
    guide with_two{.goal = &pattern_0, .companions = {&pattern_1, &pattern_2}, .var_count = 1};
    NiceMock<MockListActiveGoals> goals;
    NiceMock<MockGetGoalExpr> exprs;
    NiceMock<MockTryMatch> patterns;
    guide_matcher<NiceMock<MockListActiveGoals>, NiceMock<MockGetGoalExpr>, NiceMock<MockTryMatch>>
        matcher{goals, exprs, patterns};
};

}

TEST_F(GuideMatcherTest, WithoutCompanionsTheGoalsShapeDecides) {
    match(&pattern_0, expr_a, none, filled_a);
    EXPECT_TRUE(matcher.matches(alone, &goal_a));
    EXPECT_FALSE(matcher.matches(alone, &goal_b));
}

TEST_F(GuideMatcherTest, ACompanionThatIsNotThereKeepsTheGuideFromMatching) {
    match(&pattern_0, expr_a, none, filled_a);
    EXPECT_FALSE(matcher.matches(with_one, &goal_a));
}

TEST_F(GuideMatcherTest, ACompanionIsMatchedWithWhatTheGoalFilledIn) {
    match(&pattern_0, expr_a, none, filled_a);
    match(&pattern_1, expr_c, none, filled_c);
    EXPECT_FALSE(matcher.matches(with_one, &goal_a));
    match(&pattern_1, expr_b, filled_a, filled_a);
    EXPECT_TRUE(matcher.matches(with_one, &goal_a));
}

TEST_F(GuideMatcherTest, AGoalIsNotItsOwnCompanion) {
    match(&pattern_0, expr_a, none, filled_a);
    match(&pattern_1, expr_a, filled_a, filled_a);
    EXPECT_FALSE(matcher.matches(with_one, &goal_a));
}

TEST_F(GuideMatcherTest, TwoCompanionsNeedTwoGoals) {
    match(&pattern_0, expr_a, none, filled_a);
    match(&pattern_1, expr_b, filled_a, filled_a);
    match(&pattern_2, expr_b, filled_a, filled_a);
    EXPECT_FALSE(matcher.matches(with_two, &goal_a));
    match(&pattern_2, expr_c, filled_a, filled_a);
    EXPECT_TRUE(matcher.matches(with_two, &goal_a));
}

// Either goal can be the first companion, but only one of them leaves the second companion a match. Both ways round are
// tried, so that the test does not depend on the order the goals are listed in.
TEST_F(GuideMatcherTest, AnotherGoalIsTriedForACompanionWhenTheRestDoNotMatch) {
    match(&pattern_0, expr_a, none, none);
    match(&pattern_1, expr_b, none, filled_b);
    match(&pattern_1, expr_c, none, filled_c);
    EXPECT_FALSE(matcher.matches(with_two, &goal_a));
    match(&pattern_2, expr_c, filled_b, filled_b);
    EXPECT_TRUE(matcher.matches(with_two, &goal_a));
    ON_CALL(patterns, try_match(&pattern_2, expr_c, Eq(filled_b))).WillByDefault(Return(false));
    match(&pattern_2, expr_b, filled_c, filled_c);
    EXPECT_TRUE(matcher.matches(with_two, &goal_a));
}
