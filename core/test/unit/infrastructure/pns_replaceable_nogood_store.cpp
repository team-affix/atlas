#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_replaceable_nogood_store.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

namespace {

struct PnsReplaceableNogoodStoreTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    pns_replaceable_nogood_store store;
};

}

TEST_F(PnsReplaceableNogoodStoreTest, APathThatWasNotLearnedIsNoNogood) {
    EXPECT_EQ(store.find_nogood(&node), nullptr);
}

TEST_F(PnsReplaceableNogoodStoreTest, LearningAPathAgainReplacesItsConflictSet) {
    store.insert_nogood(&other_node, pns_conflict_set::of({&node, &other_node}));
    store.insert_nogood(&other_node, pns_conflict_set::of({&other_node}));
    ASSERT_NE(store.find_nogood(&other_node), nullptr);
    EXPECT_EQ(*store.find_nogood(&other_node), pns_conflict_set::of({&other_node}));
}
