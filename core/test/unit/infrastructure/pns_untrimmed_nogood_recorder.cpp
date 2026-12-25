#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_untrimmed_nogood_recorder.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockInsertNogood {
    MOCK_METHOD(void, insert_nogood, (const pns_path*, pns_conflict_set));
};

struct MockPushUntrimmed {
    MOCK_METHOD(void, push_untrimmed, (const pns_path*));
};

struct PnsUntrimmedNogoodRecorderTest : public ::testing::Test {
    pns_path decision{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path nogood{.parent = &decision, .resolution = nullptr, .depth = 2};
    StrictMock<MockInsertNogood> insert_nogood;
    StrictMock<MockPushUntrimmed> push_untrimmed;
    pns_untrimmed_nogood_recorder<StrictMock<MockInsertNogood>, StrictMock<MockPushUntrimmed>> recorder{
        insert_nogood, push_untrimmed};
};

}

TEST_F(PnsUntrimmedNogoodRecorderTest, ANogoodIsInsertedThenRecordedAsUntrimmed) {
    InSequence order;
    EXPECT_CALL(insert_nogood, insert_nogood(&nogood, pns_conflict_set::of({&decision})));
    EXPECT_CALL(push_untrimmed, push_untrimmed(&nogood));
    recorder.insert_nogood(&nogood, pns_conflict_set::of({&decision}));
}
