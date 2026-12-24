#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_turn_taker.hpp"
#include "infrastructure/ra_rule_id_set.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockChooseGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct MockFilterNogoods {
    MOCK_METHOD(void, filter_nogoods, (const goal_lineage*));
};

struct MockDetectConflict {
    MOCK_METHOD(bool, detect, (const goal_lineage*));
};

struct MockPushFrame {
    MOCK_METHOD(void, push_frame, ());
};

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(const ra_rule_id_set&, get, (const goal_lineage*), (const));
};

struct MockMakeResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, make_resolution_lineage, (const goal_lineage*, rule_id));
};

struct MockChooseOption {
    MOCK_METHOD(const resolution_lineage*, choose_option, (const std::vector<const resolution_lineage*>&));
};

struct MockAdvance {
    MOCK_METHOD(const pns_path*, advance, (const resolution_lineage*));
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

struct PnsTurnTakerTest : public ::testing::Test {
    PnsTurnTakerTest() {
        ON_CALL(goal_chooser, choose_goal()).WillByDefault(Return(&goal));
        ON_CALL(conflicts, detect(&goal)).WillByDefault(Return(false));
        ON_CALL(candidate_rules, get(&goal)).WillByDefault(ReturnRef(candidates));
        ON_CALL(lineages, make_resolution_lineage(&goal, 0)).WillByDefault(Return(&option_0));
        ON_CALL(lineages, make_resolution_lineage(&goal, 1)).WillByDefault(Return(&option_1));
        ON_CALL(advancer, advance(&option_1)).WillByDefault(Return(&node));
        ON_CALL(advancer, advance(&option_0)).WillByDefault(Return(&node));
        ON_CALL(depth, solver_frame_depth()).WillByDefault(Return(4));
        ON_CALL(decisions, count()).WillByDefault(Return(2));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage option_0{.parent = &goal, .idx = 0};
    resolution_lineage option_1{.parent = &goal, .idx = 1};
    pns_path node{.parent = nullptr, .resolution = &option_1, .depth = 1};
    ra_rule_id_set candidates;

    NiceMock<MockChooseGoal> goal_chooser;
    StrictMock<MockFilterNogoods> filter;
    NiceMock<MockDetectConflict> conflicts;
    StrictMock<MockPushFrame> frames;
    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    NiceMock<MockMakeResolutionLineage> lineages;
    StrictMock<MockChooseOption> chooser;
    NiceMock<MockAdvance> advancer;
    StrictMock<MockIncrementDecisionCount> increments;
    NiceMock<MockGetSolverFrameDepth> depth;
    NiceMock<MockGetDecisionCount> decisions;
    StrictMock<MockRecordTurn> turns;
    pns_turn_taker<NiceMock<MockChooseGoal>, StrictMock<MockFilterNogoods>, NiceMock<MockDetectConflict>,
                   StrictMock<MockPushFrame>, NiceMock<MockGetGoalCandidateRuleIds>,
                   NiceMock<MockMakeResolutionLineage>, StrictMock<MockChooseOption>, NiceMock<MockAdvance>,
                   StrictMock<MockIncrementDecisionCount>, NiceMock<MockGetSolverFrameDepth>,
                   NiceMock<MockGetDecisionCount>, StrictMock<MockRecordTurn>>
        taker{goal_chooser, filter, conflicts, frames, candidate_rules, lineages, chooser, advancer, increments, depth,
              decisions, turns};
};

}

TEST_F(PnsTurnTakerTest, AGoalLeftWithoutCandidatesByNogoodsIsAConflictAndPushesNoFrame) {
    ON_CALL(conflicts, detect(&goal)).WillByDefault(Return(true));
    EXPECT_CALL(filter, filter_nogoods(&goal));
    EXPECT_FALSE(taker.take_turn().has_value());
}

TEST_F(PnsTurnTakerTest, ATurnWithTwoOptionsFiltersPushesChoosesAdvancesAndRecordsADecision) {
    candidates.insert(0);
    candidates.insert(1);
    const std::vector<const resolution_lineage*> options{&option_0, &option_1};
    InSequence order;
    EXPECT_CALL(filter, filter_nogoods(&goal));
    EXPECT_CALL(frames, push_frame());
    EXPECT_CALL(chooser, choose_option(options)).WillOnce(Return(&option_1));
    EXPECT_CALL(advancer, advance(&option_1)).WillOnce(Return(&node));
    EXPECT_CALL(increments, increment());
    EXPECT_CALL(turns, record_turn(&node, (pns_turn_record{.options = options, .turn_count = 3, .decision_count = 2})));
    EXPECT_EQ(taker.take_turn(), std::optional<const resolution_lineage*>{&option_1});
}

TEST_F(PnsTurnTakerTest, ATurnWithOneOptionIsRecordedWithoutCountingADecision) {
    candidates.insert(0);
    const std::vector<const resolution_lineage*> options{&option_0};
    EXPECT_CALL(filter, filter_nogoods(&goal));
    EXPECT_CALL(frames, push_frame());
    EXPECT_CALL(chooser, choose_option(options)).WillOnce(Return(&option_0));
    EXPECT_CALL(turns, record_turn(&node, (pns_turn_record{.options = options, .turn_count = 3, .decision_count = 2})));
    EXPECT_EQ(taker.take_turn(), std::optional<const resolution_lineage*>{&option_0});
}
