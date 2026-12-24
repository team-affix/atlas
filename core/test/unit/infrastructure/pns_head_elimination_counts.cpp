#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/pns_head_elimination_counts.hpp"

namespace {

struct PnsHeadEliminationCountsTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other{.parent = nullptr, .idx = 1};
    pns_head_elimination_counts counts;

    void count_candidates(const goal_lineage* gl, size_t candidates, size_t survivors) {
        for (size_t i = 0; i < candidates; ++i)
            counts.count_candidate(gl);
        for (size_t i = 0; i < survivors; ++i)
            counts.count_survivor(gl);
    }
};

}

TEST_F(PnsHeadEliminationCountsTest, TheFractionIsTheSurvivorsOverTheCandidates) {
    count_candidates(&goal, 4, 3);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(&goal), 0.75);
}

TEST_F(PnsHeadEliminationCountsTest, AHeadEliminationRemovesOneSurvivor) {
    count_candidates(&goal, 4, 3);
    counts.count_head_elimination(&goal);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(&goal), 0.5);
}

TEST_F(PnsHeadEliminationCountsTest, GoalsAreCountedSeparately) {
    count_candidates(&goal, 2, 2);
    count_candidates(&other, 3, 1);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(&goal), 1.0);
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(&other), 1.0 / 3.0);
}

TEST_F(PnsHeadEliminationCountsTest, PoppingAFrameUndoesTheEliminationsMadeSinceItWasPushed) {
    count_candidates(&goal, 4, 4);
    counts.push_frame();
    counts.count_head_elimination(&goal);
    counts.count_head_elimination(&goal);
    counts.pop_frame();
    EXPECT_DOUBLE_EQ(counts.find_survivor_fraction(&goal), 1.0);
}

TEST_F(PnsHeadEliminationCountsTest, PoppingAFrameForgetsAGoalCountedSinceItWasPushed) {
    counts.push_frame();
    count_candidates(&goal, 2, 1);
    counts.pop_frame();
    EXPECT_THROW(counts.find_survivor_fraction(&goal), std::out_of_range);
}

TEST_F(PnsHeadEliminationCountsTest, ASurvivorCannotOutnumberTheCandidates) {
    count_candidates(&goal, 1, 1);
    EXPECT_THROW(counts.count_survivor(&goal), std::logic_error);
}

TEST_F(PnsHeadEliminationCountsTest, AnEliminationNeedsASurvivor) {
    count_candidates(&goal, 2, 0);
    EXPECT_THROW(counts.count_head_elimination(&goal), std::logic_error);
}
