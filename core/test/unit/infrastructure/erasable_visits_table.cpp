#include <gtest/gtest.h>
#include "infrastructure/erasable_visits_table.hpp"

namespace {

struct ErasableVisitsTableTest : public ::testing::Test {
    erasable_visits_table visits{};
};

}

TEST_F(ErasableVisitsTableTest, ANodeNeverVisitedHasNoVisits) {
    EXPECT_EQ(visits.get_visits(3), 0u);
}

TEST_F(ErasableVisitsTableTest, SetVisitsAreReadBack) {
    visits.set_visits(3, 5);
    EXPECT_EQ(visits.get_visits(3), 5u);
}

TEST_F(ErasableVisitsTableTest, AnErasedNodeHasNoVisitsAndOthersKeepTheirs) {
    visits.set_visits(3, 5);
    visits.set_visits(4, 6);
    visits.erase_visits(3);
    EXPECT_EQ(visits.get_visits(3), 0u);
    EXPECT_EQ(visits.get_visits(4), 6u);
}
