#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_head_elimination_counting_deactivator.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockCountHeadElimination {
    MOCK_METHOD(void, count_head_elimination, (const goal_lineage*));
};

struct MockDeactivateCandidate {
    MOCK_METHOD(void, deactivate, (const resolution_lineage*));
};

struct PnsHeadEliminationCountingDeactivatorTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 2};
    StrictMock<MockCountHeadElimination> counts;
    StrictMock<MockDeactivateCandidate> deactivator;
    pns_head_elimination_counting_deactivator<StrictMock<MockCountHeadElimination>,
                                              StrictMock<MockDeactivateCandidate>>
        counting_deactivator{counts, deactivator};
};

}

TEST_F(PnsHeadEliminationCountingDeactivatorTest, TheEliminationIsCountedAgainstTheGoalThenTheCandidateDeactivated) {
    InSequence order;
    EXPECT_CALL(counts, count_head_elimination(&goal));
    EXPECT_CALL(deactivator, deactivate(&candidate));
    counting_deactivator.deactivate(&candidate);
}
