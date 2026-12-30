#include <gtest/gtest.h>
#include "infrastructure/silent_guide.hpp"

namespace {

struct SilentGuideTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    solver_view view{};
    silent_guide guide;
};

}

TEST_F(SilentGuideTest, EveryChoiceIsLeftToTheSolver) {
    EXPECT_EQ(guide.try_choose_goal(view), std::nullopt);
    EXPECT_EQ(guide.try_choose_candidate(view, &goal, {2, 5}), std::nullopt);
}
