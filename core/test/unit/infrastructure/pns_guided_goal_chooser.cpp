#include <set>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_guided_goal_chooser.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockListGuidedGoals {
    MOCK_METHOD((const std::set<const goal_lineage*>&), list_guided_goals, ());
};

struct MockAssignShortlist {
    MOCK_METHOD(void, assign_goals, ((const std::set<const goal_lineage*>&)));
};

struct MockChooseTurnGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct PnsGuidedGoalChooserTest : public ::testing::Test {
    goal_lineage goal_a{.parent = nullptr, .idx = 0};
    goal_lineage goal_b{.parent = nullptr, .idx = 1};
    std::set<const goal_lineage*> guided{&goal_a, &goal_b};
    std::set<const goal_lineage*> none{};
    MockListGuidedGoals guides;
    MockAssignShortlist shortlist;
    MockChooseTurnGoal turn_chooser;
    pns_guided_goal_chooser<MockListGuidedGoals, MockAssignShortlist, MockChooseTurnGoal> chooser{
        guides, shortlist, turn_chooser};
};

}

TEST_F(PnsGuidedGoalChooserTest, TheGuidedGoalsAreShortlistedBeforeTheTurnChooserPicksTheOneThatTakesItsTurn) {
    InSequence order;
    EXPECT_CALL(guides, list_guided_goals()).WillOnce(ReturnRef(guided));
    EXPECT_CALL(shortlist, assign_goals(guided));
    EXPECT_CALL(turn_chooser, choose_goal()).WillOnce(Return(&goal_b));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &goal_b, .unit = false}));
}

TEST_F(PnsGuidedGoalChooserTest, NothingIsChosenShortlistedOrAskedWhenTheGuidesNameNoGoal) {
    EXPECT_CALL(guides, list_guided_goals()).WillOnce(ReturnRef(none));
    EXPECT_CALL(shortlist, assign_goals(::testing::_)).Times(0);
    EXPECT_CALL(turn_chooser, choose_goal()).Times(0);
    EXPECT_FALSE(chooser.choose_goal().has_value());
}
