#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_trimming_retractor.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockRetract {
    MOCK_METHOD(void, retract, (double, size_t));
};

struct MockPopUntrimmed {
    MOCK_METHOD(std::optional<const pns_path*>, pop_untrimmed, ());
};

struct MockTrimBelow {
    MOCK_METHOD(void, trim_below, (const pns_path*));
};

struct PnsTrimmingRetractorTest : public ::testing::Test {
    pns_path older{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path newer{.parent = &older, .resolution = nullptr, .depth = 2};
    StrictMock<MockRetract> retract;
    StrictMock<MockPopUntrimmed> pop_untrimmed;
    StrictMock<MockTrimBelow> trim_below;
    pns_trimming_retractor<StrictMock<MockRetract>, StrictMock<MockPopUntrimmed>, StrictMock<MockTrimBelow>>
        retractor{retract, pop_untrimmed, trim_below};
};

}

TEST_F(PnsTrimmingRetractorTest, WithNoUntrimmedNogoodItOnlyRetracts) {
    InSequence order;
    EXPECT_CALL(retract, retract(-2.0, 3));
    EXPECT_CALL(pop_untrimmed, pop_untrimmed()).WillOnce(Return(std::nullopt));
    retractor.retract(-2.0, 3);
}

TEST_F(PnsTrimmingRetractorTest, ItRetractsThenTrimsBelowEachUntrimmedNogood) {
    InSequence order;
    EXPECT_CALL(retract, retract(-2.0, 3));
    EXPECT_CALL(pop_untrimmed, pop_untrimmed()).WillOnce(Return(&newer));
    EXPECT_CALL(trim_below, trim_below(&newer));
    EXPECT_CALL(pop_untrimmed, pop_untrimmed()).WillOnce(Return(&older));
    EXPECT_CALL(trim_below, trim_below(&older));
    EXPECT_CALL(pop_untrimmed, pop_untrimmed()).WillOnce(Return(std::nullopt));
    retractor.retract(-2.0, 3);
}
