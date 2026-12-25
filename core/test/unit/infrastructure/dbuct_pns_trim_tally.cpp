#include <gtest/gtest.h>
#include "infrastructure/dbuct_pns_trim_tally.hpp"

namespace {

struct DbuctPnsTrimTallyTest : public ::testing::Test {
    dbuct_pns_trim_tally tally{};
};

}

TEST_F(DbuctPnsTrimTallyTest, NothingRecordedTotalsZero) {
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0}));
}

TEST_F(DbuctPnsTrimTallyTest, EachTrimCountsOneNogoodAndAddsItsErasedNodes) {
    tally.record_trim(4, 2);
    tally.record_trim(0, 3);
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 2, .path_nodes = 4, .tree_nodes = 5}));
}
