#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_residency_retractor.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockRetract {
    MOCK_METHOD(void, retract, (double, size_t));
};

struct MockTrimResidency {
    MOCK_METHOD(void, trim_residency, ());
};

struct MockAdvanceEpoch {
    MOCK_METHOD(void, advance_epoch, ());
};

struct PnsResidencyRetractorTest : public ::testing::Test {
    StrictMock<MockRetract> retract;
    StrictMock<MockTrimResidency> trim_residency;
    StrictMock<MockAdvanceEpoch> advance_epoch;
    pns_residency_retractor<StrictMock<MockRetract>, StrictMock<MockTrimResidency>, StrictMock<MockAdvanceEpoch>>
        retractor{retract, trim_residency, advance_epoch};
};

}

TEST_F(PnsResidencyRetractorTest, ItRetractsThenTrimsResidencyThenStartsANewEpoch) {
    InSequence order;
    EXPECT_CALL(retract, retract(-3.0, 4));
    EXPECT_CALL(trim_residency, trim_residency());
    EXPECT_CALL(advance_epoch, advance_epoch());
    retractor.retract(-3.0, 4);
}
