#include <limits>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_solver.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockActivateInitialGoals {
    MOCK_METHOD(bool, activate_initial_goals_and_candidates, ());
};

struct MockRunEpisode {
    MOCK_METHOD(sim_termination, run, ());
};

struct MockCollectDecisions {
    MOCK_METHOD(pns_conflict_set, collect_decisions, (), (const));
};

struct MockFindConflictGoal {
    MOCK_METHOD(const goal_lineage*, find_conflict_goal, (), (const));
};

struct MockFindConflictSet {
    MOCK_METHOD(pns_conflict_set, find_conflict_set, (const goal_lineage*));
};

struct MockLearnNogoods {
    MOCK_METHOD(std::optional<const pns_path*>, learn, (pns_conflict_set));
};

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockGetSolutionReward {
    MOCK_METHOD(double, solution_reward, (), (const));
};

struct MockGetConflictReward {
    MOCK_METHOD(double, conflict_reward, (const pns_path*), (const));
};

struct MockGetExhaustionReward {
    MOCK_METHOD(double, exhaustion_reward, (), (const));
};

struct MockRetract {
    MOCK_METHOD(void, retract, (double, size_t));
};

std::vector<sim_termination> collect_terminations(coroutine<sim_termination, void>& solve, size_t limit) {
    std::vector<sim_termination> terminations;
    while (!solve.done() && terminations.size() < limit) {
        solve.resume();
        if (!solve.has_yield())
            continue;
        terminations.push_back(solve.consume_yield());
    }
    return terminations;
}

struct PnsSolverTest : public ::testing::Test {
    PnsSolverTest() {
        ON_CALL(activator, activate_initial_goals_and_candidates()).WillByDefault(Return(true));
        ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(&decision_turn));
        ON_CALL(conflict_goals, find_conflict_goal()).WillByDefault(Return(&goal));
        ON_CALL(conflict_sets, find_conflict_set(&goal)).WillByDefault(Return(conflict_set));
        ON_CALL(collector, collect_decisions()).WillByDefault(Return(path_decisions));
        ON_CALL(solution_rewards, solution_reward()).WillByDefault(Return(0.0));
        ON_CALL(conflict_rewards, conflict_reward(&decision)).WillByDefault(Return(-3.0));
        ON_CALL(exhaustion_rewards, exhaustion_reward()).WillByDefault(Return(-5.0));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    pns_path decision{.parent = nullptr, .resolution = nullptr, .depth = 4};
    pns_path other_decision{.parent = nullptr, .resolution = nullptr, .depth = 2};
    pns_turn_record decision_turn{.options = {}, .turn_count = 3, .decision_count = 3};
    pns_conflict_set conflict_set = pns_conflict_set::of({&decision});
    pns_conflict_set path_decisions = pns_conflict_set::of({&decision, &other_decision});

    NiceMock<MockActivateInitialGoals> activator;
    StrictMock<MockRunEpisode> episodes;
    NiceMock<MockCollectDecisions> collector;
    NiceMock<MockFindConflictGoal> conflict_goals;
    NiceMock<MockFindConflictSet> conflict_sets;
    StrictMock<MockLearnNogoods> learner;
    NiceMock<MockFindTurn> turns;
    NiceMock<MockGetSolutionReward> solution_rewards;
    NiceMock<MockGetConflictReward> conflict_rewards;
    NiceMock<MockGetExhaustionReward> exhaustion_rewards;
    StrictMock<MockRetract> retractor;
    pns_solver<NiceMock<MockActivateInitialGoals>, StrictMock<MockRunEpisode>, NiceMock<MockCollectDecisions>,
               NiceMock<MockFindConflictGoal>, NiceMock<MockFindConflictSet>, StrictMock<MockLearnNogoods>,
               NiceMock<MockFindTurn>, NiceMock<MockGetSolutionReward>, NiceMock<MockGetConflictReward>,
               NiceMock<MockGetExhaustionReward>, StrictMock<MockRetract>>
        solver{activator, episodes, collector, conflict_goals, conflict_sets, learner, turns, solution_rewards,
               conflict_rewards, exhaustion_rewards, retractor};
};

}

TEST_F(PnsSolverTest, InitialGoalsInConflictYieldOneConflictAndEnd) {
    ON_CALL(activator, activate_initial_goals_and_candidates()).WillByDefault(Return(false));
    auto solve = solver.solve();
    EXPECT_EQ(collect_terminations(solve, 10), std::vector<sim_termination>{sim_termination::conflicted});
    EXPECT_TRUE(solve.done());
}

TEST_F(PnsSolverTest, AConflictLearnsFromItsGoalAndRetractsTheReturnedDecisionWithItsReward) {
    InSequence order;
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::conflicted));
    EXPECT_CALL(learner, learn(conflict_set)).WillOnce(Return(std::optional<const pns_path*>{&decision}));
    EXPECT_CALL(retractor, retract(-3.0, 2));
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::conflicted));
    EXPECT_CALL(learner, learn(conflict_set)).WillOnce(Return(std::nullopt));
    auto solve = solver.solve();
    EXPECT_EQ(collect_terminations(solve, 10),
              (std::vector<sim_termination>{sim_termination::conflicted, sim_termination::conflicted}));
    EXPECT_TRUE(solve.done());
}

TEST_F(PnsSolverTest, ASolutionIsYieldedThenLearnedFromEveryDecisionOnThePath) {
    InSequence order;
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::solved));
    EXPECT_CALL(learner, learn(path_decisions)).WillOnce(Return(std::optional<const pns_path*>{&decision}));
    EXPECT_CALL(retractor, retract(0.0, 2));
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::solved));
    EXPECT_CALL(learner, learn(path_decisions)).WillOnce(Return(std::nullopt));
    auto solve = solver.solve();
    EXPECT_EQ(collect_terminations(solve, 10),
              (std::vector<sim_termination>{sim_termination::solved, sim_termination::solved}));
    EXPECT_TRUE(solve.done());
}

TEST_F(PnsSolverTest, AnEpisodeThatSpentItsBudgetLearnsNothingAndRetractsOnlyAsTheChooserDoes) {
    InSequence order;
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::depth_exceeded));
    EXPECT_CALL(retractor, retract(-5.0, std::numeric_limits<size_t>::max()));
    EXPECT_CALL(episodes, run()).WillOnce(Return(sim_termination::conflicted));
    EXPECT_CALL(learner, learn(conflict_set)).WillOnce(Return(std::nullopt));
    auto solve = solver.solve();
    EXPECT_EQ(collect_terminations(solve, 10),
              (std::vector<sim_termination>{sim_termination::depth_exceeded, sim_termination::conflicted}));
    EXPECT_TRUE(solve.done());
}
