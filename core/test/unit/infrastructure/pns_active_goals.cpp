#include <set>
#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/pns_active_goals.hpp"

namespace {

using goal_set_t = std::set<const goal_lineage*>;

struct PnsActiveGoalsTest : public ::testing::Test {
    goal_lineage first{.parent = nullptr, .idx = 0};
    goal_lineage second{.parent = nullptr, .idx = 1};
    goal_lineage third{.parent = nullptr, .idx = 2};
    pns_active_goals goals{};
};

}

TEST_F(PnsActiveGoalsTest, NoGoalsIsEmpty) {
    EXPECT_TRUE(goals.empty());
    EXPECT_TRUE(goals.list_active_goals().empty());
}

TEST_F(PnsActiveGoalsTest, InsertedGoalsAreActiveAndListed) {
    goals.insert_active_goal(&third);
    goals.insert_active_goal(&first);
    EXPECT_FALSE(goals.empty());
    EXPECT_TRUE(goals.is_active_goal(&first));
    EXPECT_FALSE(goals.is_active_goal(&second));
    EXPECT_EQ(goals.list_active_goals(), (goal_set_t{&first, &third}));
}

TEST_F(PnsActiveGoalsTest, AnErasedGoalIsNoLongerActive) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.erase_active_goal(&first);
    EXPECT_FALSE(goals.is_active_goal(&first));
    EXPECT_EQ(goals.list_active_goals(), (goal_set_t{&second}));
}

TEST_F(PnsActiveGoalsTest, PoppingAFrameUndoesItsInsertsAndErases) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.push_frame();
    goals.erase_active_goal(&first);
    goals.insert_active_goal(&third);
    goals.pop_frame();
    EXPECT_EQ(goals.list_active_goals(), (goal_set_t{&first, &second}));
}

TEST_F(PnsActiveGoalsTest, InsertingAnActiveGoalAgainBreaksTheInvariant) {
    goals.insert_active_goal(&first);
    EXPECT_THROW(goals.insert_active_goal(&first), std::logic_error);
}

TEST_F(PnsActiveGoalsTest, ErasingAGoalThatIsNotActiveBreaksTheInvariant) {
    EXPECT_THROW(goals.erase_active_goal(&first), std::logic_error);
}
