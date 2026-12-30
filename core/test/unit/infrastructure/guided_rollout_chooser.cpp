#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guided_rollout_chooser.hpp"
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/solver_view.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockTryChooseCandidate {
    MOCK_METHOD(std::optional<rule_id>, try_choose_candidate,
                (const solver_view&, const goal_lineage*, const std::vector<rule_id>&));
};

struct MockMakeSolverView {
    MOCK_METHOD(solver_view, make, (), (const));
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindGoalChoice {
    MOCK_METHOD(const pns_goal_choice*, find_goal_choice, (const pns_path*), (const));
};

struct MockRolloutChoose {
    MOCK_METHOD(mcts_choice, rollout_choose, (const std::vector<mcts_choice>&, const std::vector<mcts_choice>&));
};

struct GuidedRolloutChooserTest : public ::testing::Test {
    GuidedRolloutChooserTest() {
        ON_CALL(view_maker, make()).WillByDefault(Return(view));
        ON_CALL(cursor, current()).WillByDefault(Return(&path));
        ON_CALL(goal_choices, find_goal_choice(&path)).WillByDefault(Return(&goal_choice));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    pns_path path{};
    pns_goal_choice goal_choice{.goal = &goal, .unit = false};
    std::vector<mcts_choice> choices{mcts_choice{rule_id{2}}, mcts_choice{rule_id{5}}};
    std::vector<rule_id> candidates{2, 5};
    solver_view view{.maker = &goal, .list_active_goals = nullptr, .get_goal_expr = nullptr, .whnf = nullptr,
                     .list_candidates = nullptr, .get_rule = nullptr, .get_functor_name = nullptr};
    MockTryChooseCandidate guide;
    NiceMock<MockMakeSolverView> view_maker;
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindGoalChoice> goal_choices;
    StrictMock<MockRolloutChoose> fallback;
    guided_rollout_chooser<MockTryChooseCandidate, NiceMock<MockMakeSolverView>, NiceMock<MockGetCurrentPath>,
                           NiceMock<MockFindGoalChoice>, StrictMock<MockRolloutChoose>>
        chooser{guide, view_maker, cursor, goal_choices, fallback};
};

}

TEST_F(GuidedRolloutChooserTest, TheGuideChoosesForTheGoalOfTheCurrentPathWithoutAskingTheFallback) {
    EXPECT_CALL(guide, try_choose_candidate(view, &goal, candidates)).WillOnce(Return(5));
    EXPECT_EQ(chooser.rollout_choose(choices, choices), mcts_choice{rule_id{5}});
}

TEST_F(GuidedRolloutChooserTest, TheFallbackChoosesWhenTheGuideLeavesIt) {
    EXPECT_CALL(guide, try_choose_candidate(view, &goal, candidates)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(fallback, rollout_choose(choices, choices)).WillOnce(Return(mcts_choice{rule_id{2}}));
    EXPECT_EQ(chooser.rollout_choose(choices, choices), mcts_choice{rule_id{2}});
}

TEST_F(GuidedRolloutChooserTest, ACandidateThatWasNotOfferedIsAnError) {
    EXPECT_CALL(guide, try_choose_candidate(view, &goal, candidates)).WillOnce(Return(9));
    EXPECT_THROW(chooser.rollout_choose(choices, choices), std::runtime_error);
}

TEST_F(GuidedRolloutChooserTest, APathWithoutAChosenGoalBreaksTheInvariant) {
    EXPECT_CALL(goal_choices, find_goal_choice(&path)).WillOnce(Return(nullptr));
    EXPECT_THROW(chooser.rollout_choose(choices, choices), std::logic_error);
}
