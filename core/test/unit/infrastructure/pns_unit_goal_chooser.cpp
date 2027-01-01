#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unit_goal_chooser.hpp"

using ::testing::Return;

namespace {

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct PnsUnitGoalChooserTest : public ::testing::Test {
    goal_lineage unit_goal{.parent = nullptr, .idx = 0};
    MockPopUnitGoal units;
    pns_unit_goal_chooser<MockPopUnitGoal> chooser{units};
};

}

TEST_F(PnsUnitGoalChooserTest, APendingUnitGoalIsChosenAsAUnitGoal) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::optional<const goal_lineage*>{&unit_goal}));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &unit_goal, .unit = true}));
}

TEST_F(PnsUnitGoalChooserTest, NothingIsChosenWhenNoUnitGoalIsPending) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(chooser.choose_goal().has_value());
}
