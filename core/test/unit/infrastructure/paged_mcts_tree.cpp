#include <cstddef>
#include <optional>
#include <utility>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/paged_mcts_tree.hpp"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockAllocateRecord {
    MOCK_METHOD(void*, allocate_record, ());
};

struct MockTouch {
    MOCK_METHOD(void, touch, (const void*));
};

using tree_t = paged_mcts_tree<MockAllocateRecord, NiceMock<MockTouch>>;
using children_t = std::vector<std::pair<mcts_choice, mcts_tree_node_id>>;

struct PagedMctsTreeTest : public ::testing::Test {
    alignas(paged_mcts_tree_record) std::byte records[4 * sizeof(paged_mcts_tree_record)];
    MockAllocateRecord allocate_record;
    NiceMock<MockTouch> touch;
    std::optional<tree_t> tree;

    mcts_tree_node_id node_at(size_t index) {
        return reinterpret_cast<mcts_tree_node_id>(records + index * sizeof(paged_mcts_tree_record));
    }

    void SetUp() override {
        EXPECT_CALL(allocate_record, allocate_record())
            .Times(::testing::AtMost(4))
            .WillOnce(Return(reinterpret_cast<void*>(node_at(0))))
            .WillOnce(Return(reinterpret_cast<void*>(node_at(1))))
            .WillOnce(Return(reinterpret_cast<void*>(node_at(2))))
            .WillOnce(Return(reinterpret_cast<void*>(node_at(3))));
        tree.emplace(allocate_record, touch);
    }
};

}

TEST_F(PagedMctsTreeTest, TheRootIsTheFirstRecordWithNoVisitsValueOrChildren) {
    const mcts_tree_node_id root = tree->get_root_node();
    EXPECT_EQ(root, node_at(0));
    EXPECT_EQ(tree->get_visits(root), 0u);
    EXPECT_EQ(tree->get_value(root), 0.0);
    EXPECT_TRUE(tree->list_children(root).empty());
}

TEST_F(PagedMctsTreeTest, WalkingAChoiceTheFirstTimeMakesANodeWithNoVisitsAndValueZero) {
    const mcts_tree_node_id child = tree->walk(tree->get_root_node(), mcts_choice{rule_id{3}});
    EXPECT_EQ(child, node_at(1));
    EXPECT_EQ(tree->get_visits(child), 0u);
    EXPECT_EQ(tree->get_value(child), 0.0);
}

TEST_F(PagedMctsTreeTest, WalkingTheSameChoiceAgainReachesTheSameNode) {
    const mcts_tree_node_id root = tree->get_root_node();
    const mcts_tree_node_id child = tree->walk(root, mcts_choice{rule_id{3}});
    tree->walk(root, mcts_choice{rule_id{4}});
    EXPECT_EQ(tree->walk(root, mcts_choice{rule_id{3}}), child);
}

TEST_F(PagedMctsTreeTest, DifferentChoicesReachDifferentNodes) {
    const mcts_tree_node_id root = tree->get_root_node();
    EXPECT_NE(tree->walk(root, mcts_choice{rule_id{3}}), tree->walk(root, mcts_choice{rule_id{4}}));
}

TEST_F(PagedMctsTreeTest, ANodesChildrenAreListedNewestFirstWithTheirChoices) {
    const mcts_tree_node_id root = tree->get_root_node();
    const mcts_tree_node_id older = tree->walk(root, mcts_choice{rule_id{3}});
    const mcts_tree_node_id newer = tree->walk(root, mcts_choice{rule_id{4}});
    EXPECT_EQ(tree->list_children(root),
              (children_t{{mcts_choice{rule_id{4}}, newer}, {mcts_choice{rule_id{3}}, older}}));
}

TEST_F(PagedMctsTreeTest, AfterItsChildrenAreErasedANodeListsNoneAndAWalkGetsANewNode) {
    const mcts_tree_node_id root = tree->get_root_node();
    const mcts_tree_node_id child = tree->walk(root, mcts_choice{rule_id{3}});
    tree->erase_children(root);
    EXPECT_TRUE(tree->list_children(root).empty());
    const mcts_tree_node_id again = tree->walk(root, mcts_choice{rule_id{3}});
    EXPECT_NE(again, child);
    EXPECT_EQ(again, node_at(2));
}

TEST_F(PagedMctsTreeTest, VisitsAreSetAndErasedToZero) {
    const mcts_tree_node_id child = tree->walk(tree->get_root_node(), mcts_choice{rule_id{3}});
    tree->set_visits(child, 7);
    EXPECT_EQ(tree->get_visits(child), 7u);
    tree->erase_visits(child);
    EXPECT_EQ(tree->get_visits(child), 0u);
}

TEST_F(PagedMctsTreeTest, ValuesAreSetAndErasedToZero) {
    const mcts_tree_node_id child = tree->walk(tree->get_root_node(), mcts_choice{rule_id{3}});
    tree->set_value(child, -2.5);
    EXPECT_EQ(tree->get_value(child), -2.5);
    tree->erase_value(child);
    EXPECT_EQ(tree->get_value(child), 0.0);
}

TEST_F(PagedMctsTreeTest, ReadingANodesVisitsTouchesItsRecord) {
    const mcts_tree_node_id child = tree->walk(tree->get_root_node(), mcts_choice{rule_id{3}});
    EXPECT_CALL(touch, touch(_)).Times(AnyNumber());
    EXPECT_CALL(touch, touch(reinterpret_cast<const void*>(child)));
    tree->get_visits(child);
}
