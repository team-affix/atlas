#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_pending_table_reads.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct PnsPendingTableReadsTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_pending_table_reads pending;
};

}

TEST_F(PnsPendingTableReadsTest, ARepeatedReadIsListedOnce) {
    const pns_table_read read{.call = &call, .answer_count = 1};
    pending.add_table_read(read);
    pending.add_table_read(read);
    EXPECT_THAT(pending.list_table_reads(), ElementsAre(read));
}

TEST_F(PnsPendingTableReadsTest, ReadsOfOneTableAtDifferentCountsAreBothKept) {
    pending.add_table_read(pns_table_read{.call = &call, .answer_count = 1});
    pending.add_table_read(pns_table_read{.call = &call, .answer_count = 2});
    EXPECT_EQ(pending.list_table_reads().size(), 2u);
}

TEST_F(PnsPendingTableReadsTest, ClearingLeavesNoReads) {
    pending.add_table_read(pns_table_read{.call = &call, .answer_count = 1});
    pending.clear_table_reads();
    EXPECT_THAT(pending.list_table_reads(), IsEmpty());
}
