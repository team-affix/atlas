#include <cstddef>
#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_paged_path_store.hpp"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockAllocateRecord {
    MOCK_METHOD(void*, allocate_record, ());
};

struct MockReleaseRecord {
    MOCK_METHOD(void, release_record, (void*));
};

struct MockTouch {
    MOCK_METHOD(void, touch, (const void*));
};

using store_t = pns_paged_path_store<MockAllocateRecord, StrictMock<MockReleaseRecord>, NiceMock<MockTouch>>;

struct PnsPagedPathStoreTest : public ::testing::Test {
    alignas(pns_paged_path_record) std::byte records[5 * sizeof(pns_paged_path_record)];
    goal_lineage first_goal{.parent = nullptr, .idx = 0};
    resolution_lineage first_rl{.parent = &first_goal, .idx = 0};
    resolution_lineage second_rl{.parent = &first_goal, .idx = 1};
    resolution_lineage third_rl{.parent = &first_goal, .idx = 2};
    MockAllocateRecord allocate_record;
    StrictMock<MockReleaseRecord> release_record;
    NiceMock<MockTouch> touch;
    std::optional<store_t> store;

    void* record_at(size_t index) {
        return records + index * sizeof(pns_paged_path_record);
    }

    void SetUp() override {
        EXPECT_CALL(allocate_record, allocate_record())
            .Times(::testing::AtMost(5))
            .WillOnce(Return(record_at(0)))
            .WillOnce(Return(record_at(1)))
            .WillOnce(Return(record_at(2)))
            .WillOnce(Return(record_at(3)))
            .WillOnce(Return(record_at(4)));
        store.emplace(allocate_record, release_record, touch);
    }
};

}

TEST_F(PnsPagedPathStoreTest, ANodeIsPlacedAtTheStartOfARecordAfterTheRootsRecord) {
    EXPECT_EQ(static_cast<const void*>(store->intern_path(nullptr, &first_rl)), record_at(1));
}

TEST_F(PnsPagedPathStoreTest, EqualPathsAreInternedToOnePointer) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* child = store->intern_path(parent, &second_rl);
    EXPECT_EQ(store->intern_path(store->intern_path(nullptr, &first_rl), &second_rl), child);
}

TEST_F(PnsPagedPathStoreTest, AnInternedNodeHoldsItsParentResolutionAndDepth) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* child = store->intern_path(parent, &second_rl);
    EXPECT_EQ(parent->parent, nullptr);
    EXPECT_EQ(parent->depth, 1u);
    EXPECT_EQ(child->parent, parent);
    EXPECT_EQ(child->resolution, &second_rl);
    EXPECT_EQ(child->depth, 2u);
}

TEST_F(PnsPagedPathStoreTest, FindingAPathNeverInternedReturnsNull) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    EXPECT_EQ(store->find_path(nullptr, &second_rl), nullptr);
    EXPECT_EQ(store->find_path(parent, &first_rl), nullptr);
}

TEST_F(PnsPagedPathStoreTest, FindingAnInternedPathReturnsItsPointer) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* child = store->intern_path(parent, &second_rl);
    EXPECT_EQ(store->find_path(nullptr, &first_rl), parent);
    EXPECT_EQ(store->find_path(parent, &second_rl), child);
}

TEST_F(PnsPagedPathStoreTest, ANewNodeHasNoChildrenNoChoiceAndNoTreeNode) {
    const pns_path* path = store->intern_path(nullptr, &first_rl);
    EXPECT_EQ(store->find_first_child(path), nullptr);
    EXPECT_EQ(store->find_goal_choice(path), nullptr);
    EXPECT_EQ(store->find_tree_node(path), nullptr);
}

TEST_F(PnsPagedPathStoreTest, ChildrenAreLinkedNewestFirst) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* older = store->intern_path(parent, &second_rl);
    const pns_path* newer = store->intern_path(parent, &third_rl);
    EXPECT_EQ(store->find_first_child(parent), newer);
    EXPECT_EQ(store->find_next_sibling(newer), older);
    EXPECT_EQ(store->find_next_sibling(older), nullptr);
}

TEST_F(PnsPagedPathStoreTest, ErasingANodeReleasesItsRecordAndClearsIt) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* child = store->intern_path(parent, &second_rl);
    store->store_goal_choice(parent, pns_goal_choice{.goal = &first_goal, .unit = true});
    store->record_tree_node(parent, 9);
    EXPECT_CALL(release_record, release_record(record_at(1)));
    store->erase_path(parent);
    EXPECT_EQ(store->find_first_child(parent), nullptr);
    EXPECT_EQ(store->find_goal_choice(parent), nullptr);
    EXPECT_EQ(store->find_tree_node(parent), nullptr);
    EXPECT_EQ(child->parent, parent);
}

TEST_F(PnsPagedPathStoreTest, DetachingANodesChildrenLeavesItWithNone) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    store->intern_path(parent, &second_rl);
    store->detach_children(parent);
    EXPECT_EQ(store->find_first_child(parent), nullptr);
    EXPECT_EQ(store->find_path(parent, &second_rl), nullptr);
}

TEST_F(PnsPagedPathStoreTest, AStoredGoalChoiceIsFoundUntilErased) {
    const pns_path* path = store->intern_path(nullptr, &first_rl);
    store->store_goal_choice(path, pns_goal_choice{.goal = &first_goal, .unit = true});
    ASSERT_NE(store->find_goal_choice(path), nullptr);
    EXPECT_EQ(*store->find_goal_choice(path), (pns_goal_choice{.goal = &first_goal, .unit = true}));
    store->erase_goal_choice(path);
    EXPECT_EQ(store->find_goal_choice(path), nullptr);
}

TEST_F(PnsPagedPathStoreTest, TheRootKeepsAGoalChoiceOfItsOwn) {
    store->store_goal_choice(nullptr, pns_goal_choice{.goal = &first_goal, .unit = false});
    ASSERT_NE(store->find_goal_choice(nullptr), nullptr);
    EXPECT_EQ(store->find_goal_choice(nullptr)->goal, &first_goal);
}

TEST_F(PnsPagedPathStoreTest, ARecordedTreeNodeIsFoundUntilErased) {
    const pns_path* turn = store->intern_path(nullptr, &first_rl);
    store->record_tree_node(turn, 0);
    ASSERT_NE(store->find_tree_node(turn), nullptr);
    EXPECT_EQ(*store->find_tree_node(turn), 0u);
    store->erase_tree_node(turn);
    EXPECT_EQ(store->find_tree_node(turn), nullptr);
}

TEST_F(PnsPagedPathStoreTest, FindingAPathTouchesTheParentAndEachChildScanned) {
    const pns_path* parent = store->intern_path(nullptr, &first_rl);
    const pns_path* older = store->intern_path(parent, &second_rl);
    store->intern_path(parent, &third_rl);
    EXPECT_CALL(touch, touch(_)).Times(AnyNumber());
    EXPECT_CALL(touch, touch(record_at(1)));
    EXPECT_CALL(touch, touch(record_at(3)));
    EXPECT_CALL(touch, touch(record_at(2)));
    EXPECT_EQ(store->find_path(parent, &second_rl), older);
}

TEST_F(PnsPagedPathStoreTest, InterningANodeTouchesItsRecord) {
    EXPECT_CALL(touch, touch(_)).Times(AnyNumber());
    EXPECT_CALL(touch, touch(record_at(1)));
    store->intern_path(nullptr, &first_rl);
}
