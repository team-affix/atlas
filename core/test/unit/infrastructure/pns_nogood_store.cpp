#include <gtest/gtest.h>
#include "infrastructure/pns_nogood_store.hpp"

namespace {

struct PnsNogoodStoreTest : public ::testing::Test {
    pns_path decision{.parent = nullptr, .resolution = nullptr};
    pns_path failed{.parent = &decision, .resolution = nullptr};
    pns_conflict_set conflict_set = pns_conflict_set::of({&decision});
    pns_nogood_store store{};
};

}

TEST_F(PnsNogoodStoreTest, APathNeverLearnedIsNoNogood) {
    EXPECT_EQ(store.find_nogood(&failed), nullptr);
}

TEST_F(PnsNogoodStoreTest, ALearnedNogoodIsFoundWithItsConflictSet) {
    store.insert_nogood(&failed, conflict_set);
    ASSERT_NE(store.find_nogood(&failed), nullptr);
    EXPECT_EQ(*store.find_nogood(&failed), conflict_set);
}

TEST_F(PnsNogoodStoreTest, TheRootCannotBeANogood) {
    EXPECT_THROW(store.insert_nogood(nullptr, conflict_set), std::logic_error);
}

TEST_F(PnsNogoodStoreTest, LearningANogoodTwiceBreaksTheInvariant) {
    store.insert_nogood(&failed, conflict_set);
    EXPECT_THROW(store.insert_nogood(&failed, conflict_set), std::logic_error);
}
