#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/pns_goal_choice_cache.hpp"

namespace {

struct PnsGoalChoiceCacheTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other_goal{.parent = nullptr, .idx = 1};
    resolution_lineage resolution{.parent = &goal, .idx = 0};
    pns_path child{.parent = nullptr, .resolution = &resolution, .depth = 1};
    pns_goal_choice_cache cache{};
};

}

TEST_F(PnsGoalChoiceCacheTest, APathNeverStoredHasNoChoice) {
    EXPECT_EQ(cache.find_goal_choice(&child), nullptr);
}

TEST_F(PnsGoalChoiceCacheTest, AStoredChoiceIsFoundForItsPath) {
    cache.store_goal_choice(&child, pns_goal_choice{.goal = &other_goal, .unit = true});
    ASSERT_NE(cache.find_goal_choice(&child), nullptr);
    EXPECT_EQ(*cache.find_goal_choice(&child), (pns_goal_choice{.goal = &other_goal, .unit = true}));
}

TEST_F(PnsGoalChoiceCacheTest, TheRootHoldsItsOwnChoice) {
    cache.store_goal_choice(nullptr, pns_goal_choice{.goal = &goal, .unit = false});
    ASSERT_NE(cache.find_goal_choice(nullptr), nullptr);
    EXPECT_EQ(*cache.find_goal_choice(nullptr), (pns_goal_choice{.goal = &goal, .unit = false}));
    EXPECT_EQ(cache.find_goal_choice(&child), nullptr);
}

TEST_F(PnsGoalChoiceCacheTest, StoringAPathsChoiceTwiceBreaksTheInvariant) {
    cache.store_goal_choice(&child, pns_goal_choice{.goal = &goal, .unit = false});
    EXPECT_THROW(cache.store_goal_choice(&child, pns_goal_choice{.goal = &other_goal, .unit = false}),
                 std::logic_error);
}
