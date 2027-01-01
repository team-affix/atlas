#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guided_goal_lister.hpp"

using ::testing::_;
using ::testing::IsEmpty;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::UnorderedElementsAre;

namespace {

struct MockListActiveGoals {
    MOCK_METHOD(const std::set<const goal_lineage*>&, list_active_goals, (), (const));
};

struct MockListGuides {
    MOCK_METHOD(const std::vector<guide>&, list_guides, (), (const));
};

struct MockMatchGuide {
    MOCK_METHOD(bool, matches, (const guide&, const goal_lineage*));
};

struct GuidedGoalListerTest : public ::testing::Test {
    GuidedGoalListerTest() {
        ON_CALL(goals, list_active_goals()).WillByDefault(ReturnRef(active));
        ON_CALL(guides, list_guides()).WillByDefault(ReturnRef(in_order));
        ON_CALL(guide_matches, matches(_, _)).WillByDefault(Return(false));
    }

    goal_lineage goal_a{.parent = nullptr, .idx = 0};
    goal_lineage goal_b{.parent = nullptr, .idx = 1};
    goal_lineage goal_c{.parent = nullptr, .idx = 2};
    expr shape_0{expr::functor{5, {}}};
    expr shape_1{expr::functor{6, {}}};
    guide first{.goal = &shape_0, .companions = {}, .guard = {}, .var_count = 0};
    guide second{.goal = &shape_1, .companions = {}, .guard = {}, .var_count = 0};
    std::set<const goal_lineage*> active{&goal_a, &goal_b, &goal_c};
    std::vector<guide> in_order{first, second};
    NiceMock<MockListActiveGoals> goals;
    NiceMock<MockListGuides> guides;
    NiceMock<MockMatchGuide> guide_matches;
    guided_goal_lister<NiceMock<MockListActiveGoals>, NiceMock<MockListGuides>, NiceMock<MockMatchGuide>>
        lister{goals, guides, guide_matches};
};

}

TEST_F(GuidedGoalListerTest, WithoutGuidesNoGoalIsMatchedOrListed) {
    in_order.clear();
    EXPECT_FALSE(lister.match_guides());
    EXPECT_TRUE(lister.list_active_goals().empty());
}

TEST_F(GuidedGoalListerTest, NoGoalIsListedWhenNoGuideMatches) {
    EXPECT_FALSE(lister.match_guides());
    EXPECT_TRUE(lister.list_active_goals().empty());
}

TEST_F(GuidedGoalListerTest, NoGoalIsListedBeforeTheGuidesAreAsked) {
    ON_CALL(guide_matches, matches(first, &goal_a)).WillByDefault(Return(true));
    EXPECT_TRUE(lister.list_active_goals().empty());
}

TEST_F(GuidedGoalListerTest, EveryGoalTheFirstGuideMatchesIsListedAndTheSecondIsNotAsked) {
    EXPECT_CALL(guide_matches, matches(first, &goal_a)).WillOnce(Return(true));
    EXPECT_CALL(guide_matches, matches(first, &goal_b)).WillOnce(Return(false));
    EXPECT_CALL(guide_matches, matches(first, &goal_c)).WillOnce(Return(true));
    EXPECT_CALL(guide_matches, matches(second, _)).Times(0);
    EXPECT_TRUE(lister.match_guides());
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_a, &goal_c));
}

TEST_F(GuidedGoalListerTest, TheSecondGuideDecidesWhenTheFirstMatchesNoGoal) {
    ON_CALL(guide_matches, matches(second, &goal_b)).WillByDefault(Return(true));
    EXPECT_TRUE(lister.match_guides());
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_b));
}

TEST_F(GuidedGoalListerTest, ListingDoesNotAskTheGuidesAgain) {
    ON_CALL(guide_matches, matches(first, &goal_a)).WillByDefault(Return(true));
    EXPECT_TRUE(lister.match_guides());
    EXPECT_CALL(guide_matches, matches(_, _)).Times(0);
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_a));
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_a));
}

TEST_F(GuidedGoalListerTest, NothingIsKeptFromTheAskingBefore) {
    ON_CALL(guide_matches, matches(first, &goal_a)).WillByDefault(Return(true));
    EXPECT_TRUE(lister.match_guides());
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_a));
    ON_CALL(guide_matches, matches(first, &goal_a)).WillByDefault(Return(false));
    ON_CALL(guide_matches, matches(first, &goal_b)).WillByDefault(Return(true));
    EXPECT_TRUE(lister.match_guides());
    EXPECT_THAT(lister.list_active_goals(), UnorderedElementsAre(&goal_b));
    ON_CALL(guide_matches, matches(first, &goal_b)).WillByDefault(Return(false));
    EXPECT_FALSE(lister.match_guides());
    EXPECT_TRUE(lister.list_active_goals().empty());
}
