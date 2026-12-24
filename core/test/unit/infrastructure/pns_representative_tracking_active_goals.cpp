#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_representative_tracking_active_goals.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockInsertActiveGoal {
    MOCK_METHOD(void, insert_active_goal, (const goal_lineage*));
};

struct MockTrackGoal {
    MOCK_METHOD(void, track_goal, (const goal_lineage*));
};

struct MockUntrackGoal {
    MOCK_METHOD(void, untrack_goal, (const goal_lineage*));
};

struct MockEraseActiveGoal {
    MOCK_METHOD(void, erase_active_goal, (const goal_lineage*));
};

struct PnsRepresentativeTrackingActiveGoalsTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    StrictMock<MockInsertActiveGoal> inserter;
    StrictMock<MockTrackGoal> tracker;
    StrictMock<MockUntrackGoal> untracker;
    StrictMock<MockEraseActiveGoal> eraser;
    pns_representative_tracking_active_goals<StrictMock<MockInsertActiveGoal>, StrictMock<MockTrackGoal>,
                                             StrictMock<MockUntrackGoal>, StrictMock<MockEraseActiveGoal>>
        active_goals{inserter, tracker, untracker, eraser};
};

}

TEST_F(PnsRepresentativeTrackingActiveGoalsTest, AnInsertedGoalIsInsertedThenTracked) {
    InSequence order;
    EXPECT_CALL(inserter, insert_active_goal(&goal));
    EXPECT_CALL(tracker, track_goal(&goal));
    active_goals.insert_active_goal(&goal);
}

TEST_F(PnsRepresentativeTrackingActiveGoalsTest, AnErasedGoalIsUntrackedThenErased) {
    InSequence order;
    EXPECT_CALL(untracker, untrack_goal(&goal));
    EXPECT_CALL(eraser, erase_active_goal(&goal));
    active_goals.erase_active_goal(&goal);
}
