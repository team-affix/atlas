#include <gtest/gtest.h>
#include "infrastructure/trimmable_tree_walker.hpp"

namespace {

struct TrimmableTreeWalkerTest : public ::testing::Test {
    const mcts_tree_node_id root = 0;
    trimmable_tree_walker walker{};
};

}

TEST_F(TrimmableTreeWalkerTest, WalkingTheSameChoiceTwiceReachesTheSameChild) {
    const mcts_tree_node_id child = walker.walk(root, rule_id{1});
    EXPECT_EQ(walker.walk(root, rule_id{1}), child);
}

TEST_F(TrimmableTreeWalkerTest, DifferentChoicesReachDifferentChildren) {
    EXPECT_NE(walker.walk(root, rule_id{1}), walker.walk(root, rule_id{2}));
}

TEST_F(TrimmableTreeWalkerTest, ANodeNeverWalkedFromHasNoChildren) {
    EXPECT_TRUE(walker.list_children(root).empty());
}

TEST_F(TrimmableTreeWalkerTest, AWalkedNodeListsEachChildByItsChoice) {
    const mcts_tree_node_id first = walker.walk(root, rule_id{1});
    const mcts_tree_node_id second = walker.walk(root, rule_id{2});
    const auto& children = walker.list_children(root);
    EXPECT_EQ(children.size(), 2u);
    EXPECT_EQ(children.at(rule_id{1}), first);
    EXPECT_EQ(children.at(rule_id{2}), second);
}

TEST_F(TrimmableTreeWalkerTest, ErasedChildrenAreNoLongerListedAndAreReachedAgainUnderNewIds) {
    const mcts_tree_node_id child = walker.walk(root, rule_id{1});
    walker.erase_children(root);
    EXPECT_TRUE(walker.list_children(root).empty());
    EXPECT_NE(walker.walk(root, rule_id{1}), child);
}

TEST_F(TrimmableTreeWalkerTest, ErasingANodesChildrenKeepsItsSiblingsChildren) {
    const mcts_tree_node_id first = walker.walk(root, rule_id{1});
    const mcts_tree_node_id second = walker.walk(root, rule_id{2});
    walker.walk(first, rule_id{3});
    walker.walk(second, rule_id{3});
    walker.erase_children(first);
    EXPECT_TRUE(walker.list_children(first).empty());
    EXPECT_EQ(walker.list_children(second).size(), 1u);
    EXPECT_EQ(walker.list_children(root).size(), 2u);
}
