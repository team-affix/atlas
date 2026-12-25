#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_nogood_trimmer.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockTrimPathsBelow {
    MOCK_METHOD(size_t, trim_paths_below, (const pns_path*));
};

struct MockTrimTreeBelow {
    MOCK_METHOD(size_t, trim_tree_below, (const pns_path*));
};

struct MockRecordTrim {
    MOCK_METHOD(void, record_trim, (size_t, size_t));
};

struct DbuctPnsNogoodTrimmerTest : public ::testing::Test {
    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 1};
    StrictMock<MockTrimPathsBelow> trim_paths_below;
    StrictMock<MockTrimTreeBelow> trim_tree_below;
    StrictMock<MockRecordTrim> record_trim;
    dbuct_pns_nogood_trimmer<StrictMock<MockTrimPathsBelow>, StrictMock<MockTrimTreeBelow>,
                             StrictMock<MockRecordTrim>>
        trimmer{trim_paths_below, trim_tree_below, record_trim};
};

}

TEST_F(DbuctPnsNogoodTrimmerTest, TrimsThePathsThenTheTreeBelowTheNogoodAndRecordsWhatEachErased) {
    InSequence order;
    EXPECT_CALL(trim_paths_below, trim_paths_below(&nogood)).WillOnce(Return(4));
    EXPECT_CALL(trim_tree_below, trim_tree_below(&nogood)).WillOnce(Return(2));
    EXPECT_CALL(record_trim, record_trim(4, 2));
    trimmer.trim_below(&nogood);
}
