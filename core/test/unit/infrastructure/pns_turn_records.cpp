#include <gtest/gtest.h>
#include "infrastructure/pns_turn_records.hpp"

namespace {

struct PnsTurnRecordsTest : public ::testing::Test {
    resolution_lineage option_a{.parent = nullptr, .idx = 0};
    resolution_lineage option_b{.parent = nullptr, .idx = 1};
    pns_path first{.parent = nullptr, .resolution = &option_a};
    pns_path second{.parent = &first, .resolution = &option_b};
    pns_turn_record decision{.options = {&option_a, &option_b}, .turn_count = 1, .decision_count = 1};
    pns_turn_record forced{.options = {&option_b}, .turn_count = 2, .decision_count = 1};
    pns_turn_records records{};
};

}

TEST_F(PnsTurnRecordsTest, ARecordedTurnIsFound) {
    records.record_turn(&first, decision);
    ASSERT_NE(records.find_turn(&first), nullptr);
    EXPECT_EQ(*records.find_turn(&first), decision);
}

TEST_F(PnsTurnRecordsTest, ANodeThatIsNoTurnHasNoRecord) {
    EXPECT_EQ(records.find_turn(&first), nullptr);
}

TEST_F(PnsTurnRecordsTest, PoppingAFrameForgetsTheTurnsRecordedSinceItWasPushed) {
    records.record_turn(&first, decision);
    records.push_frame();
    records.record_turn(&second, forced);
    records.pop_frame();
    EXPECT_NE(records.find_turn(&first), nullptr);
    EXPECT_EQ(records.find_turn(&second), nullptr);
}

TEST_F(PnsTurnRecordsTest, RecordingANodeTwiceBreaksTheInvariant) {
    records.record_turn(&first, decision);
    EXPECT_THROW(records.record_turn(&first, forced), std::logic_error);
}
