#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unification_recording_node_recorder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/rule.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockGetRule {
    MOCK_METHOD(const rule*, get_rule, (rule_id), (const));
};

struct MockGetCandidateFrameOffset {
    MOCK_METHOD(uint32_t, get, (const resolution_lineage*), (const));
};

struct MockRecordUnification {
    MOCK_METHOD(void, record_unification, (const pns_path*, pns_resolution_unification));
};

struct MockRecordNode {
    MOCK_METHOD(void, record_node, (const resolution_lineage*, const pns_path*));
};

struct PnsUnificationRecordingNodeRecorderTest : public ::testing::Test {
    PnsUnificationRecordingNodeRecorderTest() {
        ON_CALL(goal_exprs, get(&goal)).WillByDefault(Return(framed_expr{&goal_expr, 0}));
        ON_CALL(rules, get_rule(3)).WillByDefault(Return(&candidate_rule));
        ON_CALL(offsets, get(&candidate)).WillByDefault(Return(12u));
    }
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    rule candidate_rule{&head_expr, {}, 0};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    pns_path node{.parent = nullptr, .resolution = &candidate, .depth = 1};
    NiceMock<MockGetGoalExpr> goal_exprs;
    NiceMock<MockGetRule> rules;
    NiceMock<MockGetCandidateFrameOffset> offsets;
    StrictMock<MockRecordUnification> unifications;
    StrictMock<MockRecordNode> nodes;
    pns_unification_recording_node_recorder<NiceMock<MockGetGoalExpr>, NiceMock<MockGetRule>,
                                            NiceMock<MockGetCandidateFrameOffset>,
                                            StrictMock<MockRecordUnification>, StrictMock<MockRecordNode>>
        recorder{goal_exprs, rules, offsets, unifications, nodes};
};

}

TEST_F(PnsUnificationRecordingNodeRecorderTest, TheGoalAndHeadAreRecordedAgainstTheNodeThenTheNodeIsRecorded) {
    InSequence order;
    EXPECT_CALL(unifications, record_unification(&node, (pns_resolution_unification{.goal = {&goal_expr, 0},
                                                                                    .head = {&head_expr, 12}})));
    EXPECT_CALL(nodes, record_node(&candidate, &node));
    recorder.record_node(&candidate, &node);
}
