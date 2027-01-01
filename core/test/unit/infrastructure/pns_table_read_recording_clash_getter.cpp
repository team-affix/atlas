#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_read_recording_clash_getter.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockGetClashes {
    MOCK_METHOD(const std::vector<pns_clash>&, get_clashes, (const goal_lineage*), (const));
};

struct MockFindTableRead {
    MOCK_METHOD(const pns_table_read*, find_table_read, (const goal_lineage*), (const));
};

struct MockAddTableRead {
    MOCK_METHOD(void, add_table_read, (pns_table_read));
};

struct PnsTableReadRecordingClashGetterTest : public ::testing::Test {
    PnsTableReadRecordingClashGetterTest() {
        ON_CALL(clashes, get_clashes(&goal)).WillByDefault(ReturnRef(goal_clashes));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    std::vector<pns_clash> goal_clashes;
    pns_table_read read{.call = &call, .answer_count = 2};

    NiceMock<MockGetClashes> clashes;
    NiceMock<MockFindTableRead> reads;
    StrictMock<MockAddTableRead> pending;
    pns_table_read_recording_clash_getter<NiceMock<MockGetClashes>, NiceMock<MockFindTableRead>,
                                          StrictMock<MockAddTableRead>>
        sut{clashes, reads, pending};
};

}

TEST_F(PnsTableReadRecordingClashGetterTest, AGoalThatWasNotCalledAddsNoRead) {
    EXPECT_EQ(&sut.get_clashes(&goal), &goal_clashes);
}

TEST_F(PnsTableReadRecordingClashGetterTest, ACalledGoalAddsItsTableRead) {
    ON_CALL(reads, find_table_read(&goal)).WillByDefault(Return(&read));
    EXPECT_CALL(pending, add_table_read(read));
    EXPECT_EQ(&sut.get_clashes(&goal), &goal_clashes);
}
