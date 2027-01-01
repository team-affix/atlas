#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_answer_turn_taker.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/pns_turn_record.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockPushFrame {
    MOCK_METHOD(void, push_frame, ());
};

struct MockCallGoal {
    MOCK_METHOD(void, call_goal, (const goal_lineage*));
};

struct MockFindOptions {
    MOCK_METHOD(std::vector<const resolution_lineage*>, find_options, (const goal_lineage*));
};

struct MockDetectConflict {
    MOCK_METHOD(bool, detect, (const goal_lineage*));
};

struct MockChooseOption {
    MOCK_METHOD(const resolution_lineage*, choose_option, (const std::vector<const resolution_lineage*>&));
};

struct MockActivateCandidate {
    MOCK_METHOD(void, activate, (const resolution_lineage*));
};

struct MockAdvance {
    MOCK_METHOD(const pns_path*, advance, (const resolution_lineage*));
};

struct MockMakeResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, make_resolution_lineage, (const goal_lineage*, rule_id));
};

struct MockIncrementDecisionCount {
    MOCK_METHOD(void, increment, ());
};

struct MockGetSolverFrameDepth {
    MOCK_METHOD(size_t, solver_frame_depth, (), (const));
};

struct MockGetDecisionCount {
    MOCK_METHOD(size_t, count, (), (const));
};

struct MockRecordTurn {
    MOCK_METHOD(void, record_turn, (const pns_path*, pns_turn_record));
};

struct PnsAnswerTurnTakerTest : public ::testing::Test {
    PnsAnswerTurnTakerTest() {
        ON_CALL(lineages, make_resolution_lineage(&goal, k_awaited_rule_id)).WillByDefault(Return(&awaited));
        ON_CALL(depth, solver_frame_depth()).WillByDefault(Return(4));
        ON_CALL(decisions, count()).WillByDefault(Return(2));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    resolution_lineage answer_5{.parent = &goal, .idx = 5};
    resolution_lineage answer_6{.parent = &goal, .idx = 6};
    resolution_lineage awaited{.parent = &goal, .idx = k_awaited_rule_id};

    StrictMock<MockPushFrame> frames;
    StrictMock<MockCallGoal> caller;
    StrictMock<MockFindOptions> finder;
    StrictMock<MockDetectConflict> conflicts;
    StrictMock<MockChooseOption> chooser;
    StrictMock<MockActivateCandidate> activator;
    StrictMock<MockAdvance> advancer;
    NiceMock<MockMakeResolutionLineage> lineages;
    StrictMock<MockIncrementDecisionCount> increments;
    NiceMock<MockGetSolverFrameDepth> depth;
    NiceMock<MockGetDecisionCount> decisions;
    StrictMock<MockRecordTurn> turns;
    pns_answer_turn_taker<StrictMock<MockPushFrame>, StrictMock<MockCallGoal>, StrictMock<MockFindOptions>,
                          StrictMock<MockDetectConflict>, StrictMock<MockChooseOption>,
                          StrictMock<MockActivateCandidate>, StrictMock<MockAdvance>,
                          NiceMock<MockMakeResolutionLineage>, StrictMock<MockIncrementDecisionCount>,
                          NiceMock<MockGetSolverFrameDepth>, NiceMock<MockGetDecisionCount>,
                          StrictMock<MockRecordTurn>>
        sut{frames, caller, finder, conflicts, chooser, activator, advancer, lineages, increments, depth,
            decisions, turns};
};

}

TEST_F(PnsAnswerTurnTakerTest, AGoalWhoseTableHasNoOptionLeftIsAConflictInsideItsOwnFrame) {
    InSequence order;
    EXPECT_CALL(frames, push_frame());
    EXPECT_CALL(caller, call_goal(&goal));
    EXPECT_CALL(finder, find_options(&goal)).WillOnce(Return(std::vector<const resolution_lineage*>{}));
    EXPECT_CALL(conflicts, detect(&goal)).WillOnce(Return(true));
    EXPECT_FALSE(sut.take_turn(&goal).has_value());
}

TEST_F(PnsAnswerTurnTakerTest, ATurnWithTwoAnswersActivatesTheChosenOneAndCountsADecision) {
    const std::vector<const resolution_lineage*> options{&answer_5, &answer_6};
    InSequence order;
    EXPECT_CALL(frames, push_frame());
    EXPECT_CALL(caller, call_goal(&goal));
    EXPECT_CALL(finder, find_options(&goal)).WillOnce(Return(options));
    EXPECT_CALL(chooser, choose_option(options)).WillOnce(Return(&answer_6));
    EXPECT_CALL(activator, activate(&answer_6));
    EXPECT_CALL(advancer, advance(&answer_6)).WillOnce(Return(&node));
    EXPECT_CALL(increments, increment());
    EXPECT_CALL(turns, record_turn(&node, (pns_turn_record{
        .options = {&answer_5, &answer_6, &awaited}, .turn_count = 3, .decision_count = 2})));
    EXPECT_EQ(sut.take_turn(&goal), std::optional<const resolution_lineage*>{&answer_6});
}

TEST_F(PnsAnswerTurnTakerTest, ATurnWithOneAnswerIsNotCountedButStillRecordsTheAnswersToCome) {
    const std::vector<const resolution_lineage*> options{&answer_5};
    EXPECT_CALL(frames, push_frame());
    EXPECT_CALL(caller, call_goal(&goal));
    EXPECT_CALL(finder, find_options(&goal)).WillOnce(Return(options));
    EXPECT_CALL(chooser, choose_option(options)).WillOnce(Return(&answer_5));
    EXPECT_CALL(activator, activate(&answer_5));
    EXPECT_CALL(advancer, advance(&answer_5)).WillOnce(Return(&node));
    EXPECT_CALL(turns, record_turn(&node, (pns_turn_record{
        .options = {&answer_5, &awaited}, .turn_count = 3, .decision_count = 2})));
    EXPECT_EQ(sut.take_turn(&goal), std::optional<const resolution_lineage*>{&answer_5});
}
