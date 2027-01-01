#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_active_unit_goal_peeker.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockPeekUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, peek, (), (const));
};

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct MockIsActiveGoal {
    MOCK_METHOD(bool, is_active_goal, (const goal_lineage*), (const));
};

struct PnsActiveUnitGoalPeekerTest : public ::testing::Test {
    using opt_t = std::optional<const goal_lineage*>;

    goal_lineage stale{.parent = nullptr, .idx = 0};
    goal_lineage live{.parent = nullptr, .idx = 1};
    StrictMock<MockPeekUnitGoal> oldest;
    StrictMock<MockPopUnitGoal> popper;
    StrictMock<MockIsActiveGoal> active;
    pns_active_unit_goal_peeker<StrictMock<MockPeekUnitGoal>, StrictMock<MockPopUnitGoal>,
                                StrictMock<MockIsActiveGoal>> peeker{oldest, popper, active};
};

}

TEST_F(PnsActiveUnitGoalPeekerTest, NothingIsGivenWhenNoUnitGoalIsPending) {
    EXPECT_CALL(oldest, peek()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(peeker.peek().has_value());
}

TEST_F(PnsActiveUnitGoalPeekerTest, AnActiveOldestGoalIsGivenAndLeftPending) {
    EXPECT_CALL(oldest, peek()).WillOnce(Return(opt_t{&live}));
    EXPECT_CALL(active, is_active_goal(&live)).WillOnce(Return(true));
    EXPECT_EQ(peeker.peek(), &live);
}

TEST_F(PnsActiveUnitGoalPeekerTest, GoalsNoLongerActiveAreTakenOutOnTheWayToAnActiveOne) {
    InSequence order;
    EXPECT_CALL(oldest, peek()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(active, is_active_goal(&stale)).WillOnce(Return(false));
    EXPECT_CALL(popper, pop()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(oldest, peek()).WillOnce(Return(opt_t{&live}));
    EXPECT_CALL(active, is_active_goal(&live)).WillOnce(Return(true));
    EXPECT_EQ(peeker.peek(), &live);
}

TEST_F(PnsActiveUnitGoalPeekerTest, NothingIsGivenWhenEveryPendingGoalIsNoLongerActive) {
    InSequence order;
    EXPECT_CALL(oldest, peek()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(active, is_active_goal(&stale)).WillOnce(Return(false));
    EXPECT_CALL(popper, pop()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(oldest, peek()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(peeker.peek().has_value());
}
