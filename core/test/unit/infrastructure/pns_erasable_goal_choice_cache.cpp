#include <gtest/gtest.h>
#include "infrastructure/pns_erasable_goal_choice_cache.hpp"

namespace {

struct PnsErasableGoalChoiceCacheTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage resolution{.parent = &goal, .idx = 0};
    pns_path child{.parent = nullptr, .resolution = &resolution, .depth = 1};
    pns_path other{.parent = &child, .resolution = &resolution, .depth = 2};
    pns_erasable_goal_choice_cache cache{};
};

}

TEST_F(PnsErasableGoalChoiceCacheTest, APathNeverStoredHasNoChoice) {
    EXPECT_EQ(cache.find_goal_choice(&child), nullptr);
}

TEST_F(PnsErasableGoalChoiceCacheTest, AStoredChoiceIsFoundForItsPath) {
    cache.store_goal_choice(&child, pns_goal_choice{.goal = &goal, .unit = true});
    ASSERT_NE(cache.find_goal_choice(&child), nullptr);
    EXPECT_EQ(*cache.find_goal_choice(&child), (pns_goal_choice{.goal = &goal, .unit = true}));
}

TEST_F(PnsErasableGoalChoiceCacheTest, TheRootHoldsItsOwnChoice) {
    cache.store_goal_choice(nullptr, pns_goal_choice{.goal = &goal, .unit = false});
    ASSERT_NE(cache.find_goal_choice(nullptr), nullptr);
}

TEST_F(PnsErasableGoalChoiceCacheTest, AnErasedChoiceIsNoLongerFound) {
    cache.store_goal_choice(&child, pns_goal_choice{.goal = &goal, .unit = false});
    cache.erase_goal_choice(&child);
    EXPECT_EQ(cache.find_goal_choice(&child), nullptr);
}

TEST_F(PnsErasableGoalChoiceCacheTest, ErasingAPathThatHoldsNoChoiceKeepsTheOthers) {
    cache.store_goal_choice(&child, pns_goal_choice{.goal = &goal, .unit = false});
    cache.erase_goal_choice(&other);
    EXPECT_NE(cache.find_goal_choice(&child), nullptr);
}
