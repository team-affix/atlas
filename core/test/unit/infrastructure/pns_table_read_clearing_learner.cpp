#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_read_clearing_learner.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockLearnNogoods {
    MOCK_METHOD(std::optional<const pns_path*>, learn, (pns_conflict_set));
};

struct MockClearTableReads {
    MOCK_METHOD(void, clear_table_reads, ());
};

struct PnsTableReadClearingLearnerTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};

    StrictMock<MockLearnNogoods> learner;
    StrictMock<MockClearTableReads> pending;
    pns_table_read_clearing_learner<StrictMock<MockLearnNogoods>, StrictMock<MockClearTableReads>>
        sut{learner, pending};
};

}

TEST_F(PnsTableReadClearingLearnerTest, TheReadsAreClearedOnlyAfterLearning) {
    const pns_conflict_set conflict_set = pns_conflict_set::of({&node});
    InSequence order;
    EXPECT_CALL(learner, learn(conflict_set)).WillOnce(Return(&node));
    EXPECT_CALL(pending, clear_table_reads());
    EXPECT_EQ(sut.learn(conflict_set), std::optional<const pns_path*>{&node});
}
