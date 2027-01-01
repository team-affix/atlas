#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_goal_table_reads.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_table_read.hpp"

namespace {

struct PnsGoalTableReadsTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other_goal{.parent = nullptr, .idx = 1};
    pns_goal_table_reads reads;
};

}

TEST_F(PnsGoalTableReadsTest, AGoalThatReadNoTableHasNone) {
    EXPECT_EQ(reads.find_table_read(&goal), nullptr);
}

TEST_F(PnsGoalTableReadsTest, PoppingAFrameForgetsOnlyTheReadsRecordedInIt) {
    const pns_table_read kept{.call = &call, .answer_count = 2};
    reads.push_frame();
    reads.record_table_read(&goal, kept);
    reads.push_frame();
    reads.record_table_read(&other_goal, pns_table_read{.call = &other_call, .answer_count = 0});
    reads.pop_frame();
    EXPECT_EQ(reads.find_table_read(&other_goal), nullptr);
    ASSERT_NE(reads.find_table_read(&goal), nullptr);
    EXPECT_EQ(*reads.find_table_read(&goal), kept);
    reads.pop_frame();
    EXPECT_EQ(reads.find_table_read(&goal), nullptr);
}

TEST_F(PnsGoalTableReadsTest, AForgottenReadCanBeRecordedAfresh) {
    reads.push_frame();
    reads.record_table_read(&goal, pns_table_read{.call = &call, .answer_count = 0});
    reads.pop_frame();
    reads.push_frame();
    reads.record_table_read(&goal, pns_table_read{.call = &call, .answer_count = 5});
    EXPECT_EQ(reads.find_table_read(&goal)->answer_count, 5u);
}
