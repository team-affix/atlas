#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_active_unit_goal_popper.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct MockIsActiveGoal {
    MOCK_METHOD(bool, is_active_goal, (const goal_lineage*), (const));
};

struct PnsActiveUnitGoalPopperTest : public ::testing::Test {
    PnsActiveUnitGoalPopperTest() {
        ON_CALL(active, is_active_goal(&resolved)).WillByDefault(Return(false));
        ON_CALL(active, is_active_goal(&pending)).WillByDefault(Return(true));
    }

    goal_lineage resolved{.parent = nullptr, .idx = 0};
    goal_lineage pending{.parent = nullptr, .idx = 1};
    NiceMock<MockPopUnitGoal> units;
    NiceMock<MockIsActiveGoal> active;
    pns_active_unit_goal_popper<NiceMock<MockPopUnitGoal>, NiceMock<MockIsActiveGoal>> popper{units, active};
};

}

TEST_F(PnsActiveUnitGoalPopperTest, NoPendingUnitGoalPopsNothing) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::nullopt));
    EXPECT_EQ(popper.pop(), std::nullopt);
}

TEST_F(PnsActiveUnitGoalPopperTest, AnActiveUnitGoalIsPopped) {
    EXPECT_CALL(units, pop()).WillOnce(Return(std::optional<const goal_lineage*>{&pending}));
    EXPECT_EQ(popper.pop(), std::optional<const goal_lineage*>{&pending});
}

TEST_F(PnsActiveUnitGoalPopperTest, UnitGoalsNoLongerActiveArePassedOver) {
    EXPECT_CALL(units, pop())
        .WillOnce(Return(std::optional<const goal_lineage*>{&resolved}))
        .WillOnce(Return(std::optional<const goal_lineage*>{&pending}));
    EXPECT_EQ(popper.pop(), std::optional<const goal_lineage*>{&pending});
}

TEST_F(PnsActiveUnitGoalPopperTest, OnlyUnitGoalsNoLongerActivePopNothing) {
    EXPECT_CALL(units, pop())
        .WillOnce(Return(std::optional<const goal_lineage*>{&resolved}))
        .WillOnce(Return(std::nullopt));
    EXPECT_EQ(popper.pop(), std::nullopt);
}
