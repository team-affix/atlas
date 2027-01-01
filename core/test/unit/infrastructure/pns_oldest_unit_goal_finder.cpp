#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_oldest_unit_goal_finder.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindOldestUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, find_oldest, (), (const));
};

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct MockIsActiveGoal {
    MOCK_METHOD(bool, is_active_goal, (const goal_lineage*), (const));
};

struct PnsOldestUnitGoalFinderTest : public ::testing::Test {
    using opt_t = std::optional<const goal_lineage*>;

    goal_lineage stale{.parent = nullptr, .idx = 0};
    goal_lineage live{.parent = nullptr, .idx = 1};
    StrictMock<MockFindOldestUnitGoal> oldest;
    StrictMock<MockPopUnitGoal> popper;
    StrictMock<MockIsActiveGoal> active;
    pns_oldest_unit_goal_finder<StrictMock<MockFindOldestUnitGoal>, StrictMock<MockPopUnitGoal>,
                                StrictMock<MockIsActiveGoal>> finder{oldest, popper, active};
};

}

TEST_F(PnsOldestUnitGoalFinderTest, NothingIsFoundWhenNoUnitGoalIsPending) {
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(finder.find_unit_goal().has_value());
}

TEST_F(PnsOldestUnitGoalFinderTest, AnActiveOldestGoalIsFoundAndLeftPending) {
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(opt_t{&live}));
    EXPECT_CALL(active, is_active_goal(&live)).WillOnce(Return(true));
    EXPECT_EQ(finder.find_unit_goal(), &live);
}

TEST_F(PnsOldestUnitGoalFinderTest, GoalsNoLongerActiveAreTakenOutOnTheWayToAnActiveOne) {
    InSequence order;
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(active, is_active_goal(&stale)).WillOnce(Return(false));
    EXPECT_CALL(popper, pop()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(opt_t{&live}));
    EXPECT_CALL(active, is_active_goal(&live)).WillOnce(Return(true));
    EXPECT_EQ(finder.find_unit_goal(), &live);
}

TEST_F(PnsOldestUnitGoalFinderTest, NothingIsFoundWhenEveryPendingGoalIsNoLongerActive) {
    InSequence order;
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(active, is_active_goal(&stale)).WillOnce(Return(false));
    EXPECT_CALL(popper, pop()).WillOnce(Return(opt_t{&stale}));
    EXPECT_CALL(oldest, find_oldest()).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(finder.find_unit_goal().has_value());
}
