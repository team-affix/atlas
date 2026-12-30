#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/ra_rule_id_set.hpp"
#include "infrastructure/solver_view_maker.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::UnorderedElementsAre;

namespace {

struct MockListActiveGoals {
    MOCK_METHOD(const std::set<const goal_lineage*>&, list_active_goals, (), (const));
};

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr));
};

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(const ra_rule_id_set&, get, (const goal_lineage*), (const));
};

struct MockGetRule {
    MOCK_METHOD(const rule*, get_rule, (rule_id), (const));
};

struct MockGetFunctorName {
    MOCK_METHOD(const std::string&, name, (uint32_t), (const));
};

using maker_t = solver_view_maker<MockListActiveGoals, MockGetGoalExpr, MockWhnf, MockGetGoalCandidateRuleIds,
                                  MockGetRule, MockGetFunctorName>;

struct SolverViewMakerTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    expr variable{expr::var{3}};
    expr atom{expr::functor{7, {}}};
    MockListActiveGoals active_goals;
    MockGetGoalExpr goal_exprs;
    MockWhnf bindings;
    MockGetGoalCandidateRuleIds candidate_rules;
    MockGetRule rules;
    MockGetFunctorName names;
    maker_t maker{active_goals, goal_exprs, bindings, candidate_rules, rules, names};
    solver_view view = maker.make();
};

}

TEST_F(SolverViewMakerTest, EveryViewOfOneMakerIsTheSame) {
    EXPECT_EQ(maker.make(), view);
}

TEST_F(SolverViewMakerTest, TheActiveGoalsAreTheOnesListedWhenAsked) {
    const std::set<const goal_lineage*> before;
    const std::set<const goal_lineage*> after{&goal};
    EXPECT_CALL(active_goals, list_active_goals()).WillOnce(ReturnRef(before)).WillOnce(ReturnRef(after));
    EXPECT_EQ(&view.list_active_goals(view.maker), &before);
    EXPECT_EQ(&view.list_active_goals(view.maker), &after);
}

TEST_F(SolverViewMakerTest, AGoalsExpressionIsForwarded) {
    const framed_expr goal_expr{&atom, 12};
    EXPECT_CALL(goal_exprs, get(&goal)).WillOnce(Return(goal_expr));
    EXPECT_EQ(view.get_goal_expr(view.maker, &goal), goal_expr);
}

TEST_F(SolverViewMakerTest, WhatATermIsBoundToIsForwarded) {
    const framed_expr term{&variable, 5};
    const framed_expr bound{&atom, 0};
    EXPECT_CALL(bindings, whnf(term)).WillOnce(Return(bound));
    EXPECT_EQ(view.whnf(view.maker, term), bound);
}

TEST_F(SolverViewMakerTest, AGoalsCandidatesAreListed) {
    ra_rule_id_set candidates;
    candidates.insert(4);
    candidates.insert(9);
    EXPECT_CALL(candidate_rules, get(&goal)).WillOnce(ReturnRef(candidates));
    EXPECT_THAT(view.list_candidates(view.maker, &goal), UnorderedElementsAre(4, 9));
}

TEST_F(SolverViewMakerTest, ARuleIsForwarded) {
    const rule fact{&atom, {}, 0};
    EXPECT_CALL(rules, get_rule(4)).WillOnce(Return(&fact));
    EXPECT_EQ(view.get_rule(view.maker, 4), &fact);
}

TEST_F(SolverViewMakerTest, AFunctorsNameIsForwarded) {
    const std::string name = "add";
    EXPECT_CALL(names, name(7)).WillOnce(ReturnRef(name));
    EXPECT_EQ(view.get_functor_name(view.maker, 7), "add");
}
