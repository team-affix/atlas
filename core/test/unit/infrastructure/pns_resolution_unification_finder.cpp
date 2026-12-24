#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_resolution_unification_finder.hpp"
#include "value_objects/expr.hpp"

using ::testing::NiceMock;
using ::testing::Return;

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

struct PnsResolutionUnificationFinderTest : public ::testing::Test {
    PnsResolutionUnificationFinderTest() {
        ON_CALL(goal_exprs, get(&goal)).WillByDefault(Return(framed_expr{&goal_expr, 5}));
        ON_CALL(rules, get_rule(3)).WillByDefault(Return(&candidate_rule));
        ON_CALL(offsets, get(&candidate)).WillByDefault(Return(12u));
    }
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    rule candidate_rule{&head_expr, {}, 0};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    NiceMock<MockGetGoalExpr> goal_exprs;
    NiceMock<MockGetRule> rules;
    NiceMock<MockGetCandidateFrameOffset> offsets;
    pns_resolution_unification_finder<NiceMock<MockGetGoalExpr>, NiceMock<MockGetRule>,
                                      NiceMock<MockGetCandidateFrameOffset>>
        finder{goal_exprs, rules, offsets};
};

}

TEST_F(PnsResolutionUnificationFinderTest, TheGoalsExpressionAndTheRulesHeadAtTheCandidatesOffsetAreFound) {
    EXPECT_EQ(finder.find_resolution_unification(&candidate),
              (pns_resolution_unification{.goal = {&goal_expr, 5}, .head = {&head_expr, 12}}));
}
