#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unit_active_goal_eraser.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockEraseActiveGoal {
    MOCK_METHOD(void, erase_active_goal, (const goal_lineage*));
};

struct MockEraseUnitGoal {
    MOCK_METHOD(void, try_erase, (const goal_lineage*));
};

struct PnsUnitActiveGoalEraserTest : public ::testing::Test {
    goal_lineage first{.parent = nullptr, .idx = 0};
    goal_lineage second{.parent = nullptr, .idx = 1};
    StrictMock<MockEraseActiveGoal> active_goals;
    StrictMock<MockEraseUnitGoal> unit_goals;
    pns_unit_active_goal_eraser<StrictMock<MockEraseActiveGoal>, StrictMock<MockEraseUnitGoal>> eraser{active_goals,
                                                                                                    unit_goals};
};

}

TEST_F(PnsUnitActiveGoalEraserTest, TheGoalIsErasedFromTheActiveGoalsAndThenFromTheUnitGoals) {
    InSequence order;
    EXPECT_CALL(active_goals, erase_active_goal(&first));
    EXPECT_CALL(unit_goals, try_erase(&first));
    eraser.erase_active_goal(&first);
}

TEST_F(PnsUnitActiveGoalEraserTest, EachGoalErasedIsErasedFromBothOnce) {
    InSequence order;
    EXPECT_CALL(active_goals, erase_active_goal(&first));
    EXPECT_CALL(unit_goals, try_erase(&first));
    EXPECT_CALL(active_goals, erase_active_goal(&second));
    EXPECT_CALL(unit_goals, try_erase(&second));
    eraser.erase_active_goal(&first);
    eraser.erase_active_goal(&second);
}

TEST_F(PnsUnitActiveGoalEraserTest, NoOtherGoalIsErasedFromEither) {
    EXPECT_CALL(active_goals, erase_active_goal(&second)).Times(1);
    EXPECT_CALL(unit_goals, try_erase(&second)).Times(1);
    EXPECT_CALL(active_goals, erase_active_goal(&first)).Times(0);
    EXPECT_CALL(unit_goals, try_erase(&first)).Times(0);
    eraser.erase_active_goal(&second);
}
