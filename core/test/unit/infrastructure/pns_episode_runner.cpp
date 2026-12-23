#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/pns_episode_runner.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::_;
using ::testing::ByMove;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockResetBudget {
    MOCK_METHOD(void, reset, ());
};

struct MockDetectSolution {
    MOCK_METHOD(bool, detect, (), (const));
};

struct MockCheckBudgetSpent {
    MOCK_METHOD(bool, is_spent, (), (const));
};

struct MockPopUnitGoal {
    MOCK_METHOD(std::optional<const goal_lineage*>, pop, ());
};

struct MockGetUnitResolution {
    MOCK_METHOD(const resolution_lineage*, get, (const goal_lineage*));
};

struct MockAdvance {
    MOCK_METHOD(const pns_path*, advance, (const resolution_lineage*));
};

struct MockTakeTurn {
    MOCK_METHOD(std::optional<const resolution_lineage*>, take_turn, ());
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockRecordResolutionNode {
    MOCK_METHOD(void, record_node, (const resolution_lineage*, const pns_path*));
};

struct MockConstrain {
    MOCK_METHOD((coroutine<const resolution_lineage*, void>), constrain, (const resolution_lineage*));
};

struct MockRoute {
    MOCK_METHOD(elimination_result, route, (const resolution_lineage*));
};

struct MockDetectConflict {
    MOCK_METHOD(bool, detect, (const goal_lineage*));
};

struct MockDetectUnitGoal {
    MOCK_METHOD(bool, detect, (const goal_lineage*), (const));
};

struct MockPushUnitGoal {
    MOCK_METHOD(void, push, (const goal_lineage*));
};

struct MockResolve {
    MOCK_METHOD(bool, resolve, (const resolution_lineage*));
};

coroutine<const resolution_lineage*, void> no_eliminations() {
    co_return;
}

coroutine<const resolution_lineage*, void> one_elimination(const resolution_lineage* rl) {
    co_yield rl;
}

// Each test drives one resolution, then the goals read as solved.
struct PnsEpisodeRunnerTest : public ::testing::Test {
    PnsEpisodeRunnerTest() {
        ON_CALL(solution, detect()).WillByDefault(Return(false));
        ON_CALL(budget, is_spent()).WillByDefault(Return(false));
        ON_CALL(units, pop()).WillByDefault(Return(std::nullopt));
        ON_CALL(cursor, current()).WillByDefault(Return(&node));
        ON_CALL(turns, take_turn()).WillByDefault(Return(std::optional<const resolution_lineage*>{&chosen}));
        ON_CALL(resolver, resolve(_)).WillByDefault(Return(true));
        ON_CALL(conflicts, detect(_)).WillByDefault(Return(false));
        ON_CALL(unit_detector, detect(_)).WillByDefault(Return(false));
    }

    void solve_after_one_resolution() {
        EXPECT_CALL(solution, detect()).WillOnce(Return(false)).WillOnce(Return(true));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    goal_lineage other_goal{.parent = nullptr, .idx = 1};
    resolution_lineage chosen{.parent = &goal, .idx = 0};
    resolution_lineage eliminated{.parent = &other_goal, .idx = 3};
    pns_path node{.parent = nullptr, .resolution = &chosen, .depth = 1};

    NiceMock<MockResetBudget> resets;
    NiceMock<MockDetectSolution> solution;
    NiceMock<MockCheckBudgetSpent> budget;
    NiceMock<MockPopUnitGoal> units;
    NiceMock<MockGetUnitResolution> unit_resolutions;
    NiceMock<MockAdvance> advancer;
    NiceMock<MockTakeTurn> turns;
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockRecordResolutionNode> nodes;
    NiceMock<MockConstrain> mhu;
    NiceMock<MockRoute> router;
    NiceMock<MockDetectConflict> conflicts;
    NiceMock<MockDetectUnitGoal> unit_detector;
    StrictMock<MockPushUnitGoal> unit_pusher;
    NiceMock<MockResolve> resolver;
    pns_episode_runner<NiceMock<MockResetBudget>, NiceMock<MockDetectSolution>, NiceMock<MockCheckBudgetSpent>,
                       NiceMock<MockPopUnitGoal>, NiceMock<MockGetUnitResolution>, NiceMock<MockAdvance>,
                       NiceMock<MockTakeTurn>, NiceMock<MockGetCurrentPath>, NiceMock<MockRecordResolutionNode>,
                       NiceMock<MockConstrain>, NiceMock<MockRoute>, NiceMock<MockDetectConflict>,
                       NiceMock<MockDetectUnitGoal>, StrictMock<MockPushUnitGoal>, NiceMock<MockResolve>>
        runner{resets, solution, budget, units, unit_resolutions, advancer, turns, cursor, nodes, mhu, router,
               conflicts, unit_detector, unit_pusher, resolver};
};

}

TEST_F(PnsEpisodeRunnerTest, TheBudgetIsResetAndSolvedGoalsEndTheEpisode) {
    InSequence order;
    EXPECT_CALL(resets, reset());
    EXPECT_CALL(solution, detect()).WillOnce(Return(true));
    EXPECT_EQ(runner.run(), sim_termination::solved);
}

TEST_F(PnsEpisodeRunnerTest, ASpentBudgetEndsTheEpisodeBeforeAResolution) {
    ON_CALL(budget, is_spent()).WillByDefault(Return(true));
    EXPECT_CALL(units, pop()).Times(0);
    EXPECT_CALL(turns, take_turn()).Times(0);
    EXPECT_EQ(runner.run(), sim_termination::depth_exceeded);
}

TEST_F(PnsEpisodeRunnerTest, APendingUnitGoalIsResolvedBeforeAnyTurn) {
    solve_after_one_resolution();
    EXPECT_CALL(units, pop()).WillOnce(Return(std::optional<const goal_lineage*>{&goal}));
    EXPECT_CALL(unit_resolutions, get(&goal)).WillOnce(Return(&chosen));
    EXPECT_CALL(turns, take_turn()).Times(0);
    InSequence order;
    EXPECT_CALL(advancer, advance(&chosen));
    EXPECT_CALL(nodes, record_node(&chosen, &node));
    EXPECT_CALL(mhu, constrain(&chosen)).WillOnce(Return(ByMove(no_eliminations())));
    EXPECT_CALL(resolver, resolve(&chosen)).WillOnce(Return(true));
    EXPECT_EQ(runner.run(), sim_termination::solved);
}

TEST_F(PnsEpisodeRunnerTest, WithNoUnitGoalTheOldestGoalTakesItsTurnAndTheResolutionIsRecorded) {
    solve_after_one_resolution();
    EXPECT_CALL(advancer, advance(_)).Times(0);
    InSequence order;
    EXPECT_CALL(turns, take_turn()).WillOnce(Return(std::optional<const resolution_lineage*>{&chosen}));
    EXPECT_CALL(nodes, record_node(&chosen, &node));
    EXPECT_CALL(mhu, constrain(&chosen)).WillOnce(Return(ByMove(no_eliminations())));
    EXPECT_CALL(resolver, resolve(&chosen)).WillOnce(Return(true));
    EXPECT_EQ(runner.run(), sim_termination::solved);
}

TEST_F(PnsEpisodeRunnerTest, ATurnInConflictEndsTheEpisodeInConflict) {
    ON_CALL(turns, take_turn()).WillByDefault(Return(std::nullopt));
    EXPECT_EQ(runner.run(), sim_termination::conflicted);
}

TEST_F(PnsEpisodeRunnerTest, AnEliminationThatLeavesAGoalWithoutCandidatesEndsTheEpisodeInConflict) {
    EXPECT_CALL(mhu, constrain(&chosen)).WillOnce(Return(ByMove(one_elimination(&eliminated))));
    EXPECT_CALL(router, route(&eliminated)).WillOnce(Return(elimination_result::eliminated));
    EXPECT_CALL(conflicts, detect(&other_goal)).WillOnce(Return(true));
    EXPECT_CALL(resolver, resolve(_)).Times(0);
    EXPECT_EQ(runner.run(), sim_termination::conflicted);
}

TEST_F(PnsEpisodeRunnerTest, AnEliminationThatLeavesAGoalOneCandidateQueuesItAsAUnitGoal) {
    solve_after_one_resolution();
    EXPECT_CALL(mhu, constrain(&chosen)).WillOnce(Return(ByMove(one_elimination(&eliminated))));
    EXPECT_CALL(router, route(&eliminated)).WillOnce(Return(elimination_result::eliminated));
    EXPECT_CALL(unit_detector, detect(&other_goal)).WillOnce(Return(true));
    EXPECT_CALL(unit_pusher, push(&other_goal));
    EXPECT_EQ(runner.run(), sim_termination::solved);
}

TEST_F(PnsEpisodeRunnerTest, AResolutionWhoseSubgoalsConflictEndsTheEpisodeInConflict) {
    EXPECT_CALL(mhu, constrain(&chosen)).WillOnce(Return(ByMove(no_eliminations())));
    EXPECT_CALL(resolver, resolve(&chosen)).WillOnce(Return(false));
    EXPECT_EQ(runner.run(), sim_termination::conflicted);
}
