#include <gtest/gtest.h>
#include "infrastructure/pns_erasable_nogood_store.hpp"

namespace {

struct PnsErasableNogoodStoreTest : public ::testing::Test {
    resolution_lineage resolution{.parent = nullptr, .idx = 0};
    pns_path decision{.parent = nullptr, .resolution = &resolution, .depth = 1};
    pns_path nogood{.parent = &decision, .resolution = &resolution, .depth = 2};
    pns_path other{.parent = &decision, .resolution = nullptr, .depth = 2};
    pns_erasable_nogood_store store{};
};

}

TEST_F(PnsErasableNogoodStoreTest, APathNeverInsertedIsNoNogood) {
    EXPECT_EQ(store.find_nogood(&nogood), nullptr);
}

TEST_F(PnsErasableNogoodStoreTest, AnInsertedNogoodIsFoundWithItsConflictSet) {
    store.insert_nogood(&nogood, pns_conflict_set::of({&decision}));
    ASSERT_NE(store.find_nogood(&nogood), nullptr);
    EXPECT_EQ(*store.find_nogood(&nogood), pns_conflict_set::of({&decision}));
}

TEST_F(PnsErasableNogoodStoreTest, AnErasedNogoodIsNoLongerFound) {
    store.insert_nogood(&nogood, pns_conflict_set::of({&decision}));
    store.erase_nogood(&nogood);
    EXPECT_EQ(store.find_nogood(&nogood), nullptr);
}

TEST_F(PnsErasableNogoodStoreTest, ErasingAPathThatHoldsNoNogoodKeepsTheOthers) {
    store.insert_nogood(&nogood, pns_conflict_set::of({&decision}));
    store.erase_nogood(&other);
    EXPECT_NE(store.find_nogood(&nogood), nullptr);
}
