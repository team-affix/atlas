#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_goal_statistics_frame_hub.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockFrames {
    MOCK_METHOD(void, push_frame, ());
    MOCK_METHOD(void, pop_frame, ());
};

using strict_frames_t = StrictMock<MockFrames>;

struct PnsGoalStatisticsFrameHubTest : public ::testing::Test {
    strict_frames_t turn;
    strict_frames_t head_eliminations;
    strict_frames_t representatives;
    pns_goal_statistics_frame_hub<strict_frames_t, strict_frames_t, strict_frames_t, strict_frames_t,
                                  strict_frames_t, strict_frames_t>
        hub{turn, turn, head_eliminations, head_eliminations, representatives, representatives};
};

}

TEST_F(PnsGoalStatisticsFrameHubTest, PushingPushesTheTurnThenTheStatistics) {
    InSequence order;
    EXPECT_CALL(turn, push_frame());
    EXPECT_CALL(head_eliminations, push_frame());
    EXPECT_CALL(representatives, push_frame());
    hub.push_frame();
}

TEST_F(PnsGoalStatisticsFrameHubTest, PoppingMirrorsPushing) {
    InSequence order;
    EXPECT_CALL(representatives, pop_frame());
    EXPECT_CALL(head_eliminations, pop_frame());
    EXPECT_CALL(turn, pop_frame());
    hub.pop_frame();
}
