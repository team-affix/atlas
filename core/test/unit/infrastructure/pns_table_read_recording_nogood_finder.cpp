#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_read_recording_nogood_finder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

struct MockGetTableReads {
    MOCK_METHOD(const std::vector<pns_table_read>&, get_table_reads, (const pns_path*), (const));
};

struct MockAddTableRead {
    MOCK_METHOD(void, add_table_read, (pns_table_read));
};

struct PnsTableReadRecordingNogoodFinderTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    std::vector<pns_table_read> node_reads{{.call = &call, .answer_count = 1}, {.call = &other_call, .answer_count = 0}};
    std::vector<pns_table_read> no_reads;
    pns_conflict_set reasons;

    NiceMock<MockFindNogood> store;
    NiceMock<MockGetTableReads> nogood_reads;
    StrictMock<MockAddTableRead> pending;
    pns_table_read_recording_nogood_finder<NiceMock<MockFindNogood>, NiceMock<MockGetTableReads>,
                                           StrictMock<MockAddTableRead>>
        sut{store, nogood_reads, pending};
};

}

TEST_F(PnsTableReadRecordingNogoodFinderTest, APathThatIsNoNogoodAddsNoReads) {
    EXPECT_EQ(sut.find_nogood(&node), nullptr);
}

TEST_F(PnsTableReadRecordingNogoodFinderTest, AFoundNogoodAddsEachOfItsReads) {
    ON_CALL(store, find_nogood(&node)).WillByDefault(Return(&reasons));
    ON_CALL(nogood_reads, get_table_reads(&node)).WillByDefault(ReturnRef(node_reads));
    EXPECT_CALL(pending, add_table_read(node_reads[0]));
    EXPECT_CALL(pending, add_table_read(node_reads[1]));
    EXPECT_EQ(sut.find_nogood(&node), &reasons);
}
