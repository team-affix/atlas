#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unit_first_goal_chooser.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct MockChooseTurnGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct PnsUnitFirstGoalChooserTest : public ::testing::Test {
    PnsUnitFirstGoalChooserTest() {
        ON_CALL(units, pop()).WillByDefault(Return(std::nullopt));
        ON_CALL(turn_chooser, choose_goal()).WillByDefault(Return(&turn_goal));
    }

    goal_lineage unit_goal{.parent = nullptr, .idx = 0};
    goal_lineage turn_goal{.parent = nullptr, .idx = 1};
    NiceMock<MockPopUnitGoal> units;
    NiceMock<MockChooseTurnGoal> turn_chooser;
    pns_unit_first_goal_chooser<NiceMock<MockPopUnitGoal>, NiceMock<MockChooseTurnGoal>> chooser{units,
                                                                                               turn_chooser};
};

}

TEST_F(PnsUnitFirstGoalChooserTest, APendingUnitGoalIsChosenAsAUnitGoalWithoutAskingTheTurnChooser) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::optional<const goal_lineage*>{&unit_goal}));
    EXPECT_CALL(turn_chooser, choose_goal()).Times(0);
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &unit_goal, .unit = true}));
}

TEST_F(PnsUnitFirstGoalChooserTest, WithNoPendingUnitGoalTheTurnChoosersGoalTakesItsTurn) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(turn_chooser, choose_goal()).WillOnce(Return(&turn_goal));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &turn_goal, .unit = false}));
}
