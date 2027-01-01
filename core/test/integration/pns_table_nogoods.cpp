// Integration: nogoods that rest on tables, over the real nogood store, table reads and table answers: a nogood stands
// while its tables stay as they were read, is passed over once one grows, and can be learned again.

#include <gtest/gtest.h>
#include "infrastructure/pns_current_nogood_finder.hpp"
#include "infrastructure/pns_nogood_table_reads.hpp"
#include "infrastructure/pns_pending_table_reads.hpp"
#include "infrastructure/pns_replaceable_nogood_store.hpp"
#include "infrastructure/pns_table_answers.hpp"
#include "infrastructure/pns_table_read_recording_nogood_finder.hpp"
#include "infrastructure/pns_table_read_recording_nogood_inserter.hpp"

namespace {

struct PnsTableNogoodsIntegrationTest : public ::testing::Test {
    using current_t = pns_current_nogood_finder<pns_replaceable_nogood_store, pns_nogood_table_reads,
                                                pns_table_answers>;

    void read_table(const expr* call) {
        pending.add_table_read(pns_table_read{.call = call, .answer_count = answers.get_answers(call).size()});
    }

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_path parent{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path child{.parent = &parent, .resolution = nullptr, .depth = 2};
    pns_conflict_set parent_reasons = pns_conflict_set::of({&parent});
    pns_conflict_set child_reasons = pns_conflict_set::of({&parent, &child});
    pns_replaceable_nogood_store store;
    pns_nogood_table_reads nogood_reads;
    pns_pending_table_reads pending;
    pns_table_answers answers;
    pns_table_read_recording_nogood_inserter<pns_replaceable_nogood_store, pns_pending_table_reads,
                                             pns_nogood_table_reads>
        inserter{store, pending, nogood_reads};
    current_t current{store, nogood_reads, answers};
    pns_table_read_recording_nogood_finder<current_t, pns_nogood_table_reads, pns_pending_table_reads>
        blaming{current, nogood_reads, pending};
};

}

TEST_F(PnsTableNogoodsIntegrationTest, ANogoodExpiresWhenItsTableGrowsAndStandsAgainOnceRelearned) {
    read_table(&call);
    inserter.insert_nogood(&child, child_reasons);
    EXPECT_NE(current.find_nogood(&child), nullptr);
    answers.insert_answer(&call, 5);
    EXPECT_EQ(current.find_nogood(&child), nullptr);
    pending.clear_table_reads();
    read_table(&call);
    inserter.insert_nogood(&child, child_reasons);
    EXPECT_NE(current.find_nogood(&child), nullptr);
}

TEST_F(PnsTableNogoodsIntegrationTest, AnotherTableGrowingLeavesTheNogoodStanding) {
    read_table(&call);
    inserter.insert_nogood(&child, child_reasons);
    answers.insert_answer(&other_call, 5);
    EXPECT_NE(current.find_nogood(&child), nullptr);
}

TEST_F(PnsTableNogoodsIntegrationTest, ANogoodLearnedFromAnotherExpiresWithTheTablesOfBoth) {
    read_table(&call);
    inserter.insert_nogood(&child, child_reasons);
    pending.clear_table_reads();
    read_table(&other_call);
    ASSERT_NE(blaming.find_nogood(&child), nullptr);
    inserter.insert_nogood(&parent, parent_reasons);
    EXPECT_NE(current.find_nogood(&parent), nullptr);
    answers.insert_answer(&call, 5);
    EXPECT_EQ(current.find_nogood(&parent), nullptr);
}

TEST_F(PnsTableNogoodsIntegrationTest, AnExpiredNogoodPassesOnNoReads) {
    read_table(&call);
    inserter.insert_nogood(&child, child_reasons);
    pending.clear_table_reads();
    answers.insert_answer(&call, 5);
    EXPECT_EQ(blaming.find_nogood(&child), nullptr);
    EXPECT_TRUE(pending.list_table_reads().empty());
}
