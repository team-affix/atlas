#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/last_walk_recorder.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockWalk {
    MOCK_METHOD(mcts_tree_node_id, walk, (mcts_tree_node_id, const mcts_choice&));
};

struct LastWalkRecorderTest : public ::testing::Test {
    NiceMock<MockWalk> walk;
    last_walk_recorder<NiceMock<MockWalk>> recorder{walk};
};

}

TEST_F(LastWalkRecorderTest, NothingWalkedTakesNothing) {
    EXPECT_FALSE(recorder.take_last_walk().has_value());
}

TEST_F(LastWalkRecorderTest, AWalkReturnsTheNodeTheWalkerReached) {
    EXPECT_CALL(walk, walk(0, mcts_choice{rule_id{1}})).WillOnce(Return(7));
    EXPECT_EQ(recorder.walk(0, rule_id{1}), 7u);
}

TEST_F(LastWalkRecorderTest, TheLatestWalkIsTakenOnce) {
    EXPECT_CALL(walk, walk(0, mcts_choice{rule_id{1}})).WillOnce(Return(7));
    EXPECT_CALL(walk, walk(0, mcts_choice{rule_id{2}})).WillOnce(Return(8));
    recorder.walk(0, rule_id{1});
    recorder.walk(0, rule_id{2});
    EXPECT_EQ(recorder.take_last_walk(), std::optional<mcts_tree_node_id>(8));
    EXPECT_FALSE(recorder.take_last_walk().has_value());
}
