#include <algorithm>
#include <functional>
#include <vector>
#include <gtest/gtest.h>
#include "value_objects/pns_conflict_set.hpp"

namespace {

struct PnsConflictSetTest : public ::testing::Test {
    pns_path first{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path second{.parent = &first, .resolution = nullptr, .depth = 2};
    pns_path third{.parent = &second, .resolution = nullptr, .depth = 3};
};

}

TEST_F(PnsConflictSetTest, DecisionsGivenInAnyOrderComeOutSortedByAddress) {
    const pns_conflict_set conflict_set = pns_conflict_set::of({&third, &first, &second});
    EXPECT_TRUE(std::is_sorted(conflict_set.decisions.begin(), conflict_set.decisions.end(),
                               std::less<const pns_path*>()));
    EXPECT_EQ(conflict_set.decisions.size(), 3u);
}

TEST_F(PnsConflictSetTest, ADecisionGivenTwiceIsKeptOnce) {
    EXPECT_EQ(pns_conflict_set::of({&second, &first, &second}).decisions.size(), 2u);
}

TEST_F(PnsConflictSetTest, SetsOfTheSameDecisionsInDifferentOrdersAreEqual) {
    EXPECT_EQ(pns_conflict_set::of({&first, &third}), pns_conflict_set::of({&third, &first}));
}

TEST_F(PnsConflictSetTest, NoDecisionsMakeAnEmptySet) {
    EXPECT_TRUE(pns_conflict_set::of({}).decisions.empty());
}
