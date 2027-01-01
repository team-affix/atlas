// pns_unit_goal_queue: the goal that was pushed first is popped first, and a frame undoes its pushes and pops.

#include <optional>
#include <gtest/gtest.h>
#include "infrastructure/pns_unit_goal_queue.hpp"
#include "value_objects/lineage.hpp"

struct PnsUnitGoalQueueTest : public ::testing::Test {
    pns_unit_goal_queue goals;
    goal_lineage gl0{nullptr, 0};
    goal_lineage gl1{nullptr, 1};
    goal_lineage gl2{nullptr, 2};
    goal_lineage gl3{nullptr, 3};
};

TEST_F(PnsUnitGoalQueueTest, PoppingAnEmptyQueueGivesNothing) {
    EXPECT_EQ(goals.pop(), std::nullopt);
}

TEST_F(PnsUnitGoalQueueTest, TheGoalPushedFirstIsPoppedFirst) {
    goals.push(&gl0);
    goals.push(&gl1);
    goals.push(&gl2);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl2});
    EXPECT_EQ(goals.pop(), std::nullopt);
}

// Each goal popped pushes a newer one, as a chain of forced goals does. The goal that waited is still reached.
TEST_F(PnsUnitGoalQueueTest, AGoalThatWaitsIsPoppedBeforeTheGoalsPushedAfterIt) {
    goals.push(&gl0);
    goals.push(&gl1);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    goals.push(&gl2);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    goals.push(&gl3);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl2});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl3});
}

TEST_F(PnsUnitGoalQueueTest, PoppingAFrameTakesBackTheGoalsPushedInIt) {
    goals.push(&gl0);
    goals.push_frame();
    goals.push(&gl1);
    goals.push(&gl2);
    goals.pop_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    EXPECT_EQ(goals.pop(), std::nullopt);
}

TEST_F(PnsUnitGoalQueueTest, PoppingAFramePutsTheGoalsPoppedInItBackInFront) {
    goals.push(&gl0);
    goals.push(&gl1);
    goals.push_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    goals.pop_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    EXPECT_EQ(goals.pop(), std::nullopt);
}

TEST_F(PnsUnitGoalQueueTest, PoppingAFrameUndoesPushesAndPopsThatWereMixed) {
    goals.push(&gl0);
    goals.push(&gl1);
    goals.push_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    goals.push(&gl2);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    goals.push(&gl3);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl2});
    goals.pop_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl1});
    EXPECT_EQ(goals.pop(), std::nullopt);
}

TEST_F(PnsUnitGoalQueueTest, FramesAreUndoneOneAtATime) {
    goals.push_frame();
    goals.push(&gl0);
    goals.push_frame();
    goals.push(&gl1);
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    goals.pop_frame();
    EXPECT_EQ(goals.pop(), std::optional<const goal_lineage*>{&gl0});
    goals.pop_frame();
    EXPECT_EQ(goals.pop(), std::nullopt);
}

TEST_F(PnsUnitGoalQueueTest, AnEmptyQueueHasNoOldestGoal) {
    EXPECT_FALSE(goals.find_oldest().has_value());
}

TEST_F(PnsUnitGoalQueueTest, TheOldestGoalIsFoundWithoutBeingTakenOut) {
    goals.push_frame();
    goals.push(&gl0);
    goals.push(&gl1);
    EXPECT_EQ(goals.find_oldest(), &gl0);
    EXPECT_EQ(goals.find_oldest(), &gl0);
    EXPECT_EQ(goals.pop(), &gl0);
    EXPECT_EQ(goals.find_oldest(), &gl1);
}
