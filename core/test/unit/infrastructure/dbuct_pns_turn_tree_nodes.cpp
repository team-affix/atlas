#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/dbuct_pns_turn_tree_nodes.hpp"

namespace {

struct DbuctPnsTurnTreeNodesTest : public ::testing::Test {
    pns_path turn{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other{.parent = &turn, .resolution = nullptr, .depth = 2};
    dbuct_pns_turn_tree_nodes tree_nodes{};
};

}

TEST_F(DbuctPnsTurnTreeNodesTest, ATurnNeverRecordedHasNoTreeNode) {
    EXPECT_EQ(tree_nodes.find_tree_node(&turn), nullptr);
}

TEST_F(DbuctPnsTurnTreeNodesTest, ARecordedTreeNodeIsFoundForItsTurn) {
    tree_nodes.record_tree_node(&turn, 7);
    ASSERT_NE(tree_nodes.find_tree_node(&turn), nullptr);
    EXPECT_EQ(*tree_nodes.find_tree_node(&turn), 7u);
}

TEST_F(DbuctPnsTurnTreeNodesTest, RecordingTheSameTreeNodeAgainKeepsIt) {
    tree_nodes.record_tree_node(&turn, 7);
    tree_nodes.record_tree_node(&turn, 7);
    EXPECT_EQ(*tree_nodes.find_tree_node(&turn), 7u);
}

TEST_F(DbuctPnsTurnTreeNodesTest, RecordingADifferentTreeNodeForATurnIsRefused) {
    tree_nodes.record_tree_node(&turn, 7);
    EXPECT_THROW(tree_nodes.record_tree_node(&turn, 8), std::logic_error);
}

TEST_F(DbuctPnsTurnTreeNodesTest, AnErasedTurnHasNoTreeNode) {
    tree_nodes.record_tree_node(&turn, 7);
    tree_nodes.erase_tree_node(&turn);
    EXPECT_EQ(tree_nodes.find_tree_node(&turn), nullptr);
}

TEST_F(DbuctPnsTurnTreeNodesTest, ErasingATurnThatHoldsNoTreeNodeKeepsTheOthers) {
    tree_nodes.record_tree_node(&turn, 7);
    tree_nodes.erase_tree_node(&other);
    EXPECT_NE(tree_nodes.find_tree_node(&turn), nullptr);
}
