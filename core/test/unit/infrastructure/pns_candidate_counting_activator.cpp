#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_candidate_counting_activator.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockCountCandidate {
    MOCK_METHOD(void, count_candidate, (const goal_lineage*));
};

struct MockActivateCandidate {
    MOCK_METHOD(void, activate, (const resolution_lineage*));
};

struct PnsCandidateCountingActivatorTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    StrictMock<MockCountCandidate> counts;
    StrictMock<MockActivateCandidate> activator;
    pns_candidate_counting_activator<StrictMock<MockCountCandidate>, StrictMock<MockActivateCandidate>>
        counting_activator{counts, activator};
};

}

TEST_F(PnsCandidateCountingActivatorTest, TheCandidateIsCountedAgainstItsGoalThenActivated) {
    InSequence order;
    EXPECT_CALL(counts, count_candidate(&goal));
    EXPECT_CALL(activator, activate(&candidate));
    counting_activator.activate(&candidate);
}
