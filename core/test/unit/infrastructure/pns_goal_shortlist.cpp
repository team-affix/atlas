#include <set>
#include <gtest/gtest.h>
#include "infrastructure/pns_goal_shortlist.hpp"

namespace {

struct PnsGoalShortlistTest : public ::testing::Test {
    goal_lineage goal_a{.parent = nullptr, .idx = 0};
    goal_lineage goal_b{.parent = nullptr, .idx = 1};
    pns_goal_shortlist shortlist{};
};

}

TEST_F(PnsGoalShortlistTest, NoGoalIsListedBeforeAnyIsAssigned) {
    EXPECT_TRUE(shortlist.list_active_goals().empty());
}

TEST_F(PnsGoalShortlistTest, TheGoalsAssignedAreListed) {
    shortlist.assign_goals({&goal_a, &goal_b});
    EXPECT_EQ(shortlist.list_active_goals(), (std::set<const goal_lineage*>{&goal_a, &goal_b}));
}

TEST_F(PnsGoalShortlistTest, AssigningReplacesTheGoalsAssignedBefore) {
    shortlist.assign_goals({&goal_a});
    shortlist.assign_goals({&goal_b});
    EXPECT_EQ(shortlist.list_active_goals(), (std::set<const goal_lineage*>{&goal_b}));
}

TEST_F(PnsGoalShortlistTest, TheGoalsAreKeptWhenTheAssignedSetGoesAway) {
    {
        const std::set<const goal_lineage*> assigned{&goal_a};
        shortlist.assign_goals(assigned);
    }
    EXPECT_EQ(shortlist.list_active_goals(), (std::set<const goal_lineage*>{&goal_a}));
}
