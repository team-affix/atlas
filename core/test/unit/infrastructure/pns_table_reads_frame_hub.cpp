#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_reads_frame_hub.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockTurnFrames {
    MOCK_METHOD(void, push_frame, ());
    MOCK_METHOD(void, pop_frame, ());
};

struct MockTableReadsFrames {
    MOCK_METHOD(void, push_frame, ());
    MOCK_METHOD(void, pop_frame, ());
};

struct PnsTableReadsFrameHubTest : public ::testing::Test {

    StrictMock<MockTurnFrames> turn;
    StrictMock<MockTableReadsFrames> reads;
    pns_table_reads_frame_hub<StrictMock<MockTurnFrames>, StrictMock<MockTurnFrames>,
                              StrictMock<MockTableReadsFrames>, StrictMock<MockTableReadsFrames>>
        sut{turn, turn, reads, reads};
};

}

TEST_F(PnsTableReadsFrameHubTest, PoppingMirrorsPushing) {
    InSequence order;
    EXPECT_CALL(turn, push_frame());
    EXPECT_CALL(reads, push_frame());
    EXPECT_CALL(reads, pop_frame());
    EXPECT_CALL(turn, pop_frame());
    sut.push_frame();
    sut.pop_frame();
}
