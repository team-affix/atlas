#include <gtest/gtest.h>
#include "infrastructure/pns_path_pool.hpp"

namespace {

struct PnsPathPoolTest : public ::testing::Test {
    resolution_lineage first_rl{.parent = nullptr, .idx = 0};
    resolution_lineage second_rl{.parent = nullptr, .idx = 1};
    pns_path_pool pool{};
};

}

TEST_F(PnsPathPoolTest, EqualPathsAreInternedToOnePointer) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    EXPECT_EQ(pool.intern_path(pool.intern_path(nullptr, &first_rl), &second_rl), child);
}

TEST_F(PnsPathPoolTest, AnInternedNodeHoldsItsParentResolutionAndDepth) {
    const pns_path* parent = pool.intern_path(nullptr, &first_rl);
    const pns_path* child = pool.intern_path(parent, &second_rl);
    EXPECT_EQ(parent->depth, 1u);
    EXPECT_EQ(child->parent, parent);
    EXPECT_EQ(child->resolution, &second_rl);
    EXPECT_EQ(child->depth, 2u);
}

TEST_F(PnsPathPoolTest, PathsThatDifferInTheirPrefixAreDistinct) {
    const pns_path* through_first = pool.intern_path(pool.intern_path(nullptr, &first_rl), &second_rl);
    const pns_path* through_second = pool.intern_path(pool.intern_path(nullptr, &second_rl), &second_rl);
    EXPECT_NE(through_first, through_second);
}

TEST_F(PnsPathPoolTest, FindingAPathNeverInternedReturnsNullAndInternsNothing) {
    EXPECT_EQ(pool.find_path(nullptr, &first_rl), nullptr);
    EXPECT_EQ(pool.find_path(nullptr, &first_rl), nullptr);
}

TEST_F(PnsPathPoolTest, FindingAnInternedPathReturnsItsPointer) {
    const pns_path* interned = pool.intern_path(nullptr, &first_rl);
    EXPECT_EQ(pool.find_path(nullptr, &first_rl), interned);
}
