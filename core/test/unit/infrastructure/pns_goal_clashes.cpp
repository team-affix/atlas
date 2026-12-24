#include <gtest/gtest.h>
#include "infrastructure/pns_goal_clashes.hpp"
#include "value_objects/expr.hpp"

namespace {

struct PnsGoalClashesTest : public ::testing::Test {
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::var{1}};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other_goal{.parent = nullptr, .idx = 1};
    pns_clash first{.unification = {.goal = {&goal_expr, 0}, .head = {&head_expr, 4}}};
    pns_clash second{.unification = {.goal = {&goal_expr, 0}, .head = {&head_expr, 9}}};
    pns_goal_clashes clashes{};
};

}

TEST_F(PnsGoalClashesTest, AGoalWithoutClashesListsNone) {
    EXPECT_TRUE(clashes.get_clashes(&goal).empty());
}

TEST_F(PnsGoalClashesTest, ClashesAreListedPerGoalInTheOrderAdded) {
    clashes.add_clash(&goal, first);
    clashes.add_clash(&other_goal, second);
    clashes.add_clash(&goal, second);
    EXPECT_EQ(clashes.get_clashes(&goal), (std::vector<pns_clash>{first, second}));
    EXPECT_EQ(clashes.get_clashes(&other_goal), (std::vector<pns_clash>{second}));
}

TEST_F(PnsGoalClashesTest, PoppingAFrameForgetsTheClashesAddedSinceItWasPushed) {
    clashes.add_clash(&goal, first);
    clashes.push_frame();
    clashes.add_clash(&goal, second);
    clashes.add_clash(&other_goal, second);
    clashes.pop_frame();
    EXPECT_EQ(clashes.get_clashes(&goal), (std::vector<pns_clash>{first}));
    EXPECT_TRUE(clashes.get_clashes(&other_goal).empty());
}
