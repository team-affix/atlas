#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_conflict_goal_recorder.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockDetectConflict {
    MOCK_METHOD(bool, detect, (const goal_lineage*), (const));
};

struct PnsConflictGoalRecorderTest : public ::testing::Test {
    goal_lineage first{.parent = nullptr, .idx = 0};
    goal_lineage second{.parent = nullptr, .idx = 1};
    NiceMock<MockDetectConflict> detector;
    pns_conflict_goal_recorder<NiceMock<MockDetectConflict>> recorder{detector};
};

}

TEST_F(PnsConflictGoalRecorderTest, AGoalInConflictIsDetectedAndRemembered) {
    ON_CALL(detector, detect(&first)).WillByDefault(Return(true));
    EXPECT_TRUE(recorder.detect(&first));
    EXPECT_EQ(recorder.find_conflict_goal(), &first);
}

TEST_F(PnsConflictGoalRecorderTest, AGoalNotInConflictLeavesTheRememberedGoal) {
    ON_CALL(detector, detect(&first)).WillByDefault(Return(true));
    ON_CALL(detector, detect(&second)).WillByDefault(Return(false));
    recorder.detect(&first);
    EXPECT_FALSE(recorder.detect(&second));
    EXPECT_EQ(recorder.find_conflict_goal(), &first);
}

TEST_F(PnsConflictGoalRecorderTest, AskingBeforeAnyConflictBreaksTheInvariant) {
    EXPECT_THROW(recorder.find_conflict_goal(), std::logic_error);
}
