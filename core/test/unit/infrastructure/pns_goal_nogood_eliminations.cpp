#include <gtest/gtest.h>
#include "infrastructure/pns_goal_nogood_eliminations.hpp"

namespace {

struct PnsGoalNogoodEliminationsTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other_goal{.parent = nullptr, .idx = 1};
    pns_path first{.parent = nullptr, .resolution = nullptr};
    pns_path second{.parent = &first, .resolution = nullptr};
    pns_goal_nogood_eliminations eliminations{};
};

}

TEST_F(PnsGoalNogoodEliminationsTest, AGoalWithoutNogoodEliminationsListsNone) {
    EXPECT_TRUE(eliminations.get_nogood_eliminations(&goal).empty());
}

TEST_F(PnsGoalNogoodEliminationsTest, NogoodsAreListedPerGoalInTheOrderAdded) {
    eliminations.add_nogood_elimination(&goal, &first);
    eliminations.add_nogood_elimination(&other_goal, &second);
    eliminations.add_nogood_elimination(&goal, &second);
    EXPECT_EQ(eliminations.get_nogood_eliminations(&goal), (std::vector<const pns_path*>{&first, &second}));
    EXPECT_EQ(eliminations.get_nogood_eliminations(&other_goal), (std::vector<const pns_path*>{&second}));
}

TEST_F(PnsGoalNogoodEliminationsTest, PoppingAFrameForgetsTheEliminationsAddedSinceItWasPushed) {
    eliminations.add_nogood_elimination(&goal, &first);
    eliminations.push_frame();
    eliminations.add_nogood_elimination(&goal, &second);
    eliminations.add_nogood_elimination(&other_goal, &second);
    eliminations.pop_frame();
    EXPECT_EQ(eliminations.get_nogood_eliminations(&goal), (std::vector<const pns_path*>{&first}));
    EXPECT_TRUE(eliminations.get_nogood_eliminations(&other_goal).empty());
}
