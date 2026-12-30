#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_read_recording_nogood_inserter.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockInsertNogood {
    MOCK_METHOD(void, insert_nogood, (const pns_path*, pns_conflict_set));
};

struct MockListTableReads {
    MOCK_METHOD(std::vector<pns_table_read>, list_table_reads, (), (const));
};

struct MockSetTableReads {
    MOCK_METHOD(void, set_table_reads, (const pns_path*, std::vector<pns_table_read>));
};

struct PnsTableReadRecordingNogoodInserterTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    std::vector<pns_table_read> node_reads{{.call = &call, .answer_count = 1}, {.call = &other_call, .answer_count = 0}};
    std::vector<pns_table_read> no_reads;
    pns_conflict_set reasons;

    StrictMock<MockInsertNogood> store;
    StrictMock<MockListTableReads> pending;
    StrictMock<MockSetTableReads> nogood_reads;
    pns_table_read_recording_nogood_inserter<StrictMock<MockInsertNogood>, StrictMock<MockListTableReads>,
                                             StrictMock<MockSetTableReads>>
        sut{store, pending, nogood_reads};
};

}

TEST_F(PnsTableReadRecordingNogoodInserterTest, ANogoodIsInsertedWithTheReadsGatheredSoFar) {
    const pns_conflict_set conflict_set = pns_conflict_set::of({&node});
    EXPECT_CALL(store, insert_nogood(&node, conflict_set));
    EXPECT_CALL(pending, list_table_reads()).WillOnce(Return(node_reads));
    EXPECT_CALL(nogood_reads, set_table_reads(&node, node_reads));
    sut.insert_nogood(&node, conflict_set);
}
