#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_tree_node_erase_counter.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockEraseVisits {
    MOCK_METHOD(void, erase_visits, (mcts_tree_node_id));
};

struct MockCountTreeNode {
    MOCK_METHOD(void, count_tree_node, ());
};

struct DbuctPnsTreeNodeEraseCounterTest : public ::testing::Test {
    const mcts_tree_node_id node = 7;
    StrictMock<MockEraseVisits> erase_visits;
    StrictMock<MockCountTreeNode> count_tree_node;
    dbuct_pns_tree_node_erase_counter<StrictMock<MockEraseVisits>, StrictMock<MockCountTreeNode>> counter{erase_visits, count_tree_node};
};

}

TEST_F(DbuctPnsTreeNodeEraseCounterTest, ErasesTheTreeNodesVisitsThenCountsTheNode) {
    InSequence order;
    EXPECT_CALL(erase_visits, erase_visits(node));
    EXPECT_CALL(count_tree_node, count_tree_node());
    counter.erase_visits(node);
}
