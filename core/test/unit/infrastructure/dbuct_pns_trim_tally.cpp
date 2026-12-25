#include <gtest/gtest.h>
#include "infrastructure/dbuct_pns_trim_tally.hpp"

namespace {

struct DbuctPnsTrimTallyTest : public ::testing::Test {
    dbuct_pns_trim_tally tally{};
};

}

TEST_F(DbuctPnsTrimTallyTest, NothingCountedTotalsZero) {
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 0, .path_nodes = 0, .tree_nodes = 0}));
}

TEST_F(DbuctPnsTrimTallyTest, EachCountAddsOneToItsOwnTotal) {
    tally.count_nogood();
    tally.count_path_node();
    tally.count_path_node();
    tally.count_tree_node();
    tally.count_tree_node();
    tally.count_tree_node();
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 1, .path_nodes = 2, .tree_nodes = 3}));
}
