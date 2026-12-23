#include <gtest/gtest.h>
#include "infrastructure/pns_oldest_goals.hpp"

namespace {

struct PnsOldestGoalsTest : public ::testing::Test {
    goal_lineage first{.parent = nullptr, .idx = 0};
    goal_lineage second{.parent = nullptr, .idx = 1};
    goal_lineage third{.parent = nullptr, .idx = 2};
    pns_oldest_goals goals{};
};

}

TEST_F(PnsOldestGoalsTest, NoGoalsIsEmpty) {
    EXPECT_TRUE(goals.empty());
}

TEST_F(PnsOldestGoalsTest, TheOldestIsTheFirstActivatedWhateverItsAddress) {
    goals.insert_active_goal(&third);
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    EXPECT_EQ(goals.find_oldest(), &third);
}

TEST_F(PnsOldestGoalsTest, ErasingTheOldestMakesTheNextOneOldest) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.erase_active_goal(&first);
    EXPECT_EQ(goals.find_oldest(), &second);
    EXPECT_FALSE(goals.is_active_goal(&first));
    EXPECT_TRUE(goals.is_active_goal(&second));
}

TEST_F(PnsOldestGoalsTest, PoppingAFrameUndoesItsInserts) {
    goals.insert_active_goal(&first);
    goals.push_frame();
    goals.insert_active_goal(&second);
    goals.pop_frame();
    EXPECT_FALSE(goals.is_active_goal(&second));
    EXPECT_EQ(goals.find_oldest(), &first);
}

TEST_F(PnsOldestGoalsTest, PoppingAFrameRestoresAnErasedGoalToItsPlaceInTheOrder) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.push_frame();
    goals.erase_active_goal(&first);
    goals.insert_active_goal(&third);
    goals.pop_frame();
    EXPECT_EQ(goals.find_oldest(), &first);
    EXPECT_FALSE(goals.is_active_goal(&third));
}

TEST_F(PnsOldestGoalsTest, FindingTheOldestOfNoGoalsBreaksTheInvariant) {
    EXPECT_THROW(goals.find_oldest(), std::logic_error);
}

TEST_F(PnsOldestGoalsTest, InsertingAnActiveGoalAgainBreaksTheInvariant) {
    goals.insert_active_goal(&first);
    EXPECT_THROW(goals.insert_active_goal(&first), std::logic_error);
}
