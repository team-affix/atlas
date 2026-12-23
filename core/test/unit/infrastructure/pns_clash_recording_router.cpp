#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_clash_recording_router.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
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

struct MockRoute {
    MOCK_METHOD(elimination_result, route, (const resolution_lineage*));
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockAddClash {
    MOCK_METHOD(void, add_clash, (const goal_lineage*, pns_clash));
};

struct PnsClashRecordingRouterTest : public ::testing::Test {
    PnsClashRecordingRouterTest() {
        ON_CALL(goal_exprs, get(&goal)).WillByDefault(Return(framed_expr{&goal_expr, 0}));
        ON_CALL(rules, get_rule(3)).WillByDefault(Return(&candidate_rule));
        ON_CALL(offsets, get(&candidate)).WillByDefault(Return(12u));
        ON_CALL(current_path, current()).WillByDefault(Return(&node));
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
    StrictMock<MockRoute> router;
    NiceMock<MockGetCurrentPath> current_path;
    StrictMock<MockAddClash> clashes;
    pns_clash_recording_router<NiceMock<MockGetGoalExpr>, NiceMock<MockGetRule>,
                               NiceMock<MockGetCandidateFrameOffset>, StrictMock<MockRoute>,
                               NiceMock<MockGetCurrentPath>, StrictMock<MockAddClash>>
        recording_router{goal_exprs, rules, offsets, router, current_path, clashes};
};

}

TEST_F(PnsClashRecordingRouterTest, AnEliminatedCandidateIsRoutedAndItsGoalHeadAndTheCurrentNodeAreRecordedAsAClash) {
    InSequence order;
    EXPECT_CALL(router, route(&candidate)).WillOnce(Return(elimination_result::eliminated));
    EXPECT_CALL(clashes, add_clash(&goal, (pns_clash{.goal = {&goal_expr, 0}, .head = {&head_expr, 12}, .node = &node})));
    EXPECT_EQ(recording_router.route(&candidate), elimination_result::eliminated);
}

TEST_F(PnsClashRecordingRouterTest, ARouteThatDoesNotEliminateBreaksTheInvariant) {
    EXPECT_CALL(router, route(&candidate)).WillOnce(Return(elimination_result::added_to_backlog));
    EXPECT_THROW(recording_router.route(&candidate), std::logic_error);
}
