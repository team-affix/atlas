#include <gtest/gtest.h>
#include "infrastructure/pns_goal_ages.hpp"

namespace {

struct PnsGoalAgesTest : public ::testing::Test {
    goal_lineage first{.parent = nullptr, .idx = 0};
    goal_lineage second{.parent = nullptr, .idx = 1};
    goal_lineage third{.parent = nullptr, .idx = 2};
    pns_goal_ages goals{};
};

}

TEST_F(PnsGoalAgesTest, NoGoalsIsEmpty) {
    EXPECT_TRUE(goals.empty());
}

TEST_F(PnsGoalAgesTest, GoalsAreListedInActivationOrderWhateverTheirAddresses) {
    goals.insert_active_goal(&third);
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    EXPECT_EQ(goals.list_in_activation_order(), (std::vector<const goal_lineage*>{&third, &first, &second}));
}

TEST_F(PnsGoalAgesTest, ErasingAGoalLeavesTheOthersInActivationOrder) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.erase_active_goal(&first);
    EXPECT_EQ(goals.list_in_activation_order(), (std::vector<const goal_lineage*>{&second}));
    EXPECT_FALSE(goals.is_active_goal(&first));
    EXPECT_TRUE(goals.is_active_goal(&second));
}

TEST_F(PnsGoalAgesTest, PoppingAFrameUndoesItsInserts) {
    goals.insert_active_goal(&first);
    goals.push_frame();
    goals.insert_active_goal(&second);
    goals.pop_frame();
    EXPECT_FALSE(goals.is_active_goal(&second));
    EXPECT_EQ(goals.list_in_activation_order(), (std::vector<const goal_lineage*>{&first}));
}

TEST_F(PnsGoalAgesTest, PoppingAFrameRestoresAnErasedGoalToItsPlaceInTheOrder) {
    goals.insert_active_goal(&first);
    goals.insert_active_goal(&second);
    goals.push_frame();
    goals.erase_active_goal(&first);
    goals.insert_active_goal(&third);
    goals.pop_frame();
    EXPECT_EQ(goals.list_in_activation_order(), (std::vector<const goal_lineage*>{&first, &second}));
    EXPECT_FALSE(goals.is_active_goal(&third));
}

TEST_F(PnsGoalAgesTest, NoGoalsListsNothing) {
    EXPECT_TRUE(goals.list_in_activation_order().empty());
}

TEST_F(PnsGoalAgesTest, InsertingAnActiveGoalAgainBreaksTheInvariant) {
    goals.insert_active_goal(&first);
    EXPECT_THROW(goals.insert_active_goal(&first), std::logic_error);
}
