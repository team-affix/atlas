#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_turn_goal_chooser.hpp"

using ::testing::Return;

namespace {

struct MockChooseTurnGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct PnsTurnGoalChooserTest : public ::testing::Test {
    goal_lineage turn_goal{.parent = nullptr, .idx = 0};
    MockChooseTurnGoal turn_chooser;
    pns_turn_goal_chooser<MockChooseTurnGoal> chooser{turn_chooser};
};

}

TEST_F(PnsTurnGoalChooserTest, TheTurnChoosersGoalTakesItsTurn) {
    EXPECT_CALL(turn_chooser, choose_goal()).WillOnce(Return(&turn_goal));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &turn_goal, .unit = false}));
}
