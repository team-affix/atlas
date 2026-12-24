#include <gtest/gtest.h>
#include "infrastructure/pns_resolution_nodes.hpp"

namespace {

struct PnsResolutionNodesTest : public ::testing::Test {
    resolution_lineage first_rl{.parent = nullptr, .idx = 0};
    resolution_lineage second_rl{.parent = nullptr, .idx = 1};
    pns_path first{.parent = nullptr, .resolution = &first_rl};
    pns_path second{.parent = &first, .resolution = &second_rl};
    pns_resolution_nodes nodes{};
};

}

TEST_F(PnsResolutionNodesTest, ARecordedResolutionsNodeIsFound) {
    nodes.record_node(&first_rl, &first);
    EXPECT_EQ(nodes.find_node(&first_rl), &first);
}

TEST_F(PnsResolutionNodesTest, TheCountIsTheNumberOfResolutionsRecorded) {
    nodes.record_node(&first_rl, &first);
    nodes.record_node(&second_rl, &second);
    EXPECT_EQ(nodes.resolution_count(), 2u);
}

TEST_F(PnsResolutionNodesTest, PoppingAFrameForgetsTheResolutionsRecordedSinceItWasPushed) {
    nodes.record_node(&first_rl, &first);
    nodes.push_frame();
    nodes.record_node(&second_rl, &second);
    nodes.pop_frame();
    EXPECT_EQ(nodes.resolution_count(), 1u);
    EXPECT_THROW(nodes.find_node(&second_rl), std::out_of_range);
}

TEST_F(PnsResolutionNodesTest, RecordingAResolutionTwiceBreaksTheInvariant) {
    nodes.record_node(&first_rl, &first);
    EXPECT_THROW(nodes.record_node(&first_rl, &second), std::logic_error);
}
