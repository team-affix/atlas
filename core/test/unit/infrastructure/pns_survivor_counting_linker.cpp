#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_survivor_counting_linker.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockLinkGoalCandidate {
    MOCK_METHOD(void, link_goal_candidate, (const goal_lineage*, rule_id));
};

struct MockCountSurvivor {
    MOCK_METHOD(void, count_survivor, (const goal_lineage*));
};

struct PnsSurvivorCountingLinkerTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    StrictMock<MockLinkGoalCandidate> candidates;
    StrictMock<MockCountSurvivor> counts;
    pns_survivor_counting_linker<StrictMock<MockLinkGoalCandidate>, StrictMock<MockCountSurvivor>>
        linker{candidates, counts};
};

}

TEST_F(PnsSurvivorCountingLinkerTest, TheCandidateIsLinkedThenCountedAsASurvivor) {
    InSequence order;
    EXPECT_CALL(candidates, link_goal_candidate(&goal, 4u));
    EXPECT_CALL(counts, count_survivor(&goal));
    linker.link_goal_candidate(&goal, 4);
}
