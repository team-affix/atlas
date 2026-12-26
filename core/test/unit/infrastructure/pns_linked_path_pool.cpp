#include <set>
#include <gtest/gtest.h>
#include "infrastructure/pns_linked_path_pool.hpp"

namespace {

struct PnsLinkedPathPoolTest : public ::testing::Test {
    resolution_lineage first_rl{.parent = nullptr, .idx = 0};
    resolution_lineage second_rl{.parent = nullptr, .idx = 1};
    resolution_lineage third_rl{.parent = nullptr, .idx = 2};
    pns_linked_path_pool pool{};
};

}

TEST_F(PnsLinkedPathPoolTest, EqualPathsAreInternedToOnePointer) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    EXPECT_EQ(pool.intern_path(pool.intern_path(nullptr, &first_rl), &second_rl), child);
}

TEST_F(PnsLinkedPathPoolTest, AnInternedNodeHoldsItsParentResolutionAndDepth) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    EXPECT_EQ(parent->depth, 1u);
    EXPECT_EQ(child->parent, parent);
    EXPECT_EQ(child->resolution, &second_rl);
    EXPECT_EQ(child->depth, 2u);
}

TEST_F(PnsLinkedPathPoolTest, FindingAPathNeverInternedReturnsNull) {
    EXPECT_EQ(pool.find_path(nullptr, &first_rl), nullptr);
}

TEST_F(PnsLinkedPathPoolTest, FindingAnInternedPathReturnsItsPointer) {
    const pns_path* interned = pool.intern_path(nullptr, &first_rl);
    EXPECT_EQ(pool.find_path(nullptr, &first_rl), interned);
}

TEST_F(PnsLinkedPathPoolTest, ANewNodeHasNoChildren) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    EXPECT_EQ(pool.find_first_child(parent), nullptr);
}

TEST_F(PnsLinkedPathPoolTest, EachChildIsReachedOnceFromItsParent) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* first = pool.intern_path(parent, &first_rl);
    const pns_path* second = pool.intern_path(parent, &second_rl);
    pool.intern_path(parent, &first_rl);
    const pns_path* newest = pool.find_first_child(parent);
    ASSERT_NE(newest, nullptr);
    const pns_path* older = pool.find_next_sibling(newest);
    ASSERT_NE(older, nullptr);
    EXPECT_EQ(pool.find_next_sibling(older), nullptr);
    EXPECT_EQ((std::set<const pns_path*>{newest, older}), (std::set<const pns_path*>{first, second}));
}

TEST_F(PnsLinkedPathPoolTest, AnErasedPathIsNoLongerFound) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    pool.erase_path(child);
    EXPECT_EQ(pool.find_path(parent, &second_rl), nullptr);
}

TEST_F(PnsLinkedPathPoolTest, ADetachedNodeHasNoChildrenButKeepsItsSiblings) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* older = pool.intern_path(parent, &first_rl);
    const pns_path* newer = pool.intern_path(parent, &second_rl);
    pool.intern_path(newer, &third_rl);
    pool.detach_children(newer);
    EXPECT_EQ(pool.find_first_child(newer), nullptr);
    EXPECT_EQ(pool.find_next_sibling(newer), older);
}

TEST_F(PnsLinkedPathPoolTest, AChildInternedAfterADetachIsLinkedAgain) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    pool.erase_path(child);
    pool.detach_children(parent);
    const pns_path* again = pool.intern_path(parent, &second_rl);
    EXPECT_EQ(pool.find_first_child(parent), again);
    EXPECT_EQ(pool.find_next_sibling(again), nullptr);
}
