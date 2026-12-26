#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_nogood_trim_counter.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockTrimBelow {
    MOCK_METHOD(void, trim_below, (const pns_path*));
};

struct MockCountNogood {
    MOCK_METHOD(void, count_nogood, ());
};

struct DbuctPnsNogoodTrimCounterTest : public ::testing::Test {
    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 1};
    StrictMock<MockTrimBelow> trim_below;
    StrictMock<MockCountNogood> count_nogood;
    dbuct_pns_nogood_trim_counter<StrictMock<MockTrimBelow>, StrictMock<MockCountNogood>> counter{trim_below, count_nogood};
};

}

TEST_F(DbuctPnsNogoodTrimCounterTest, TrimsBelowTheNogoodThenCountsIt) {
    InSequence order;
    EXPECT_CALL(trim_below, trim_below(&nogood));
    EXPECT_CALL(count_nogood, count_nogood());
    counter.trim_below(&nogood);
}
