#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unit_goal_chooser.hpp"

using ::testing::Return;

namespace {

struct MockFindUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, find_unit_goal, ());
};

struct PnsUnitGoalChooserTest : public ::testing::Test {
    goal_lineage unit_goal{.parent = nullptr, .idx = 0};
    MockFindUnitGoal units;
    pns_unit_goal_chooser<MockFindUnitGoal> chooser{units};
};

}

TEST_F(PnsUnitGoalChooserTest, APendingUnitGoalIsChosenAsAUnitGoal) {
    EXPECT_CALL(units, find_unit_goal()).WillOnce(Return(std::optional<const goal_lineage*>{&unit_goal}));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &unit_goal, .unit = true}));
}

TEST_F(PnsUnitGoalChooserTest, NothingIsChosenWhenNoUnitGoalIsPending) {
    EXPECT_CALL(units, find_unit_goal()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(chooser.choose_goal().has_value());
}
