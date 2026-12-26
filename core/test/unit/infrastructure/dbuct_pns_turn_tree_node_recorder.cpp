#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_turn_tree_node_recorder.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockRecordTurn {
    MOCK_METHOD(void, record_turn, (const pns_path*, pns_turn_record));
};

struct MockTakeLastWalk {
    MOCK_METHOD(std::optional<mcts_tree_node_id>, take_last_walk, ());
};

struct MockRecordTreeNode {
    MOCK_METHOD(void, record_tree_node, (const pns_path*, mcts_tree_node_id));
};

struct DbuctPnsTurnTreeNodeRecorderTest : public ::testing::Test {
    pns_path turn{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_turn_record record{.options = {}, .turn_count = 1, .decision_count = 0};
    StrictMock<MockRecordTurn> record_turn;
    StrictMock<MockTakeLastWalk> take_last_walk;
    StrictMock<MockRecordTreeNode> record_tree_node;
    dbuct_pns_turn_tree_node_recorder<StrictMock<MockRecordTurn>, StrictMock<MockTakeLastWalk>,
                                      StrictMock<MockRecordTreeNode>>
        recorder{record_turn, take_last_walk, record_tree_node};
};

}

TEST_F(DbuctPnsTurnTreeNodeRecorderTest, ATurnIsRecordedThenTheTreeNodeItsChoiceWalkedTo) {
    InSequence order;
    EXPECT_CALL(record_turn, record_turn(&turn, record));
    EXPECT_CALL(take_last_walk, take_last_walk()).WillOnce(Return(9));
    EXPECT_CALL(record_tree_node, record_tree_node(&turn, 9));
    recorder.record_turn(&turn, record);
}

TEST_F(DbuctPnsTurnTreeNodeRecorderTest, ATurnWhoseChoiceWalkedNowhereRecordsNoTreeNode) {
    InSequence order;
    EXPECT_CALL(record_turn, record_turn(&turn, record));
    EXPECT_CALL(take_last_walk, take_last_walk()).WillOnce(Return(std::nullopt));
    recorder.record_turn(&turn, record);
}
