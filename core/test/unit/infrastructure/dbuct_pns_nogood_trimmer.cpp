#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_nogood_trimmer.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockTrimPathsBelow {
    MOCK_METHOD(void, trim_paths_below, (const pns_path*));
};

struct MockTrimTreeBelow {
    MOCK_METHOD(void, trim_tree_below, (const pns_path*));
};

struct DbuctPnsNogoodTrimmerTest : public ::testing::Test {
    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 1};
    StrictMock<MockTrimPathsBelow> trim_paths_below;
    StrictMock<MockTrimTreeBelow> trim_tree_below;
    dbuct_pns_nogood_trimmer<StrictMock<MockTrimPathsBelow>, StrictMock<MockTrimTreeBelow>> trimmer{
        trim_paths_below, trim_tree_below};
};

}

TEST_F(DbuctPnsNogoodTrimmerTest, TrimsThePathsThenTheTreeBelowTheNogood) {
    InSequence order;
    EXPECT_CALL(trim_paths_below, trim_paths_below(&nogood));
    EXPECT_CALL(trim_tree_below, trim_tree_below(&nogood));
    trimmer.trim_below(&nogood);
}
