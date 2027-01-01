#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_guided_goal_try_chooser.hpp"

using ::testing::InSequence;
using ::testing::Return;

namespace {

struct MockMatchGuides {
    MOCK_METHOD(bool, match_guides, ());
};

struct MockChooseTurnGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct PnsGuidedGoalTryChooserTest : public ::testing::Test {
    goal_lineage guided_goal{.parent = nullptr, .idx = 0};
    MockMatchGuides guides;
    MockChooseTurnGoal turn_chooser;
    pns_guided_goal_try_chooser<MockMatchGuides, MockChooseTurnGoal> chooser{guides, turn_chooser};
};

}

TEST_F(PnsGuidedGoalTryChooserTest, TheTurnChoosersGoalTakesItsTurnOnceTheGuidesHaveMatched) {
    InSequence order;
    EXPECT_CALL(guides, match_guides()).WillOnce(Return(true));
    EXPECT_CALL(turn_chooser, choose_goal()).WillOnce(Return(&guided_goal));
    EXPECT_EQ(chooser.try_choose_goal(), (pns_goal_choice{.goal = &guided_goal, .unit = false}));
}

TEST_F(PnsGuidedGoalTryChooserTest, NothingIsChosenAndTheTurnChooserIsNotAskedWhenNoGuideMatches) {
    EXPECT_CALL(guides, match_guides()).WillOnce(Return(false));
    EXPECT_CALL(turn_chooser, choose_goal()).Times(0);
    EXPECT_FALSE(chooser.try_choose_goal().has_value());
}
