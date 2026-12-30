#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guided_goal_chooser.hpp"
#include "value_objects/solver_view.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockTryChooseGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, try_choose_goal, (const solver_view&));
};

struct MockMakeSolverView {
    MOCK_METHOD(solver_view, make, (), (const));
};

struct MockIsActiveGoal {
    MOCK_METHOD(bool, is_active_goal, (const goal_lineage*), (const));
};

struct MockChooseGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct GuidedGoalChooserTest : public ::testing::Test {
    GuidedGoalChooserTest() { ON_CALL(view_maker, make()).WillByDefault(Return(view)); }

    goal_lineage guided{.parent = nullptr, .idx = 0};
    goal_lineage fallen_back{.parent = nullptr, .idx = 1};
    solver_view view{.maker = &guided, .list_active_goals = nullptr, .get_goal_expr = nullptr, .whnf = nullptr,
                     .list_candidates = nullptr, .get_rule = nullptr, .get_functor_name = nullptr};
    MockTryChooseGoal guide;
    NiceMock<MockMakeSolverView> view_maker;
    MockIsActiveGoal active_goals;
    StrictMock<MockChooseGoal> fallback;
    guided_goal_chooser<MockTryChooseGoal, NiceMock<MockMakeSolverView>, MockIsActiveGoal, StrictMock<MockChooseGoal>>
        chooser{guide, view_maker, active_goals, fallback};
};

}

TEST_F(GuidedGoalChooserTest, TheGuidesGoalIsChosenWithoutAskingTheFallback) {
    EXPECT_CALL(guide, try_choose_goal(view)).WillOnce(Return(&guided));
    EXPECT_CALL(active_goals, is_active_goal(&guided)).WillOnce(Return(true));
    EXPECT_EQ(chooser.choose_goal(), &guided);
}

TEST_F(GuidedGoalChooserTest, TheFallbackChoosesWhenTheGuideLeavesIt) {
    EXPECT_CALL(guide, try_choose_goal(view)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(fallback, choose_goal()).WillOnce(Return(&fallen_back));
    EXPECT_EQ(chooser.choose_goal(), &fallen_back);
}

TEST_F(GuidedGoalChooserTest, AGoalThatIsNotActiveIsAnError) {
    EXPECT_CALL(guide, try_choose_goal(view)).WillOnce(Return(&guided));
    EXPECT_CALL(active_goals, is_active_goal(&guided)).WillOnce(Return(false));
    EXPECT_THROW(chooser.choose_goal(), std::runtime_error);
}
