#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_query_opener.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/rule.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockMakeFunctor {
    MOCK_METHOD(const expr*, make_functor, (uint32_t, std::vector<const expr*>));
};

struct MockMakeVar {
    MOCK_METHOD(const expr*, make_var, (uint32_t));
};

struct MockGetGoalCount {
    MOCK_METHOD(size_t, count, (), (const));
};

struct MockGetGoalAt {
    MOCK_METHOD(const expr*, get, (size_t), (const));
};

struct MockPushRootGoal {
    MOCK_METHOD(void, push, (const expr*));
};

struct MockPushRule {
    MOCK_METHOD(rule_id, push_rule, (rule));
};

struct MockInsertTask {
    MOCK_METHOD(void, insert_task, (const expr*, rule_id));
};

struct MockInsertAnswer {
    MOCK_METHOD(void, insert_answer, (const expr*, rule_id));
};

struct PnsQueryOpenerTest : public ::testing::Test {
    expr var_0{expr::var{.index = 0}};
    expr var_1{expr::var{.index = 1}};
    expr var_2{expr::var{.index = 2}};
    expr root{expr::functor{.id = k_task_functor_id, .args = {}}};
    expr goal_0{expr::functor{.id = 1, .args = {}}};
    expr goal_1{expr::functor{.id = 2, .args = {}}};

    NiceMock<MockMakeFunctor> functors;
    NiceMock<MockMakeVar> vars;
    NiceMock<MockGetGoalCount> goal_count;
    NiceMock<MockGetGoalAt> goals;
    StrictMock<MockPushRootGoal> root_goals;
    StrictMock<MockPushRule> rules;
    StrictMock<MockInsertTask> tasks;
    StrictMock<MockInsertAnswer> answers;
    pns_query_opener<NiceMock<MockMakeFunctor>, NiceMock<MockMakeVar>, NiceMock<MockGetGoalCount>,
                     NiceMock<MockGetGoalAt>, StrictMock<MockPushRootGoal>, StrictMock<MockPushRule>,
                     StrictMock<MockInsertTask>, StrictMock<MockInsertAnswer>>
        sut{functors, vars, goal_count, goals, root_goals, rules, tasks, answers};
};

}

TEST_F(PnsQueryOpenerTest, TheQueryBecomesATaskOverItsVariablesAndTheRootTablesFirstAnswer) {
    ON_CALL(vars, make_var(0)).WillByDefault(Return(&var_0));
    ON_CALL(vars, make_var(1)).WillByDefault(Return(&var_1));
    ON_CALL(functors, make_functor(k_task_functor_id, std::vector<const expr*>{&var_0, &var_1}))
        .WillByDefault(Return(&root));
    ON_CALL(goal_count, count()).WillByDefault(Return(2));
    ON_CALL(goals, get(0)).WillByDefault(Return(&goal_0));
    ON_CALL(goals, get(1)).WillByDefault(Return(&goal_1));
    EXPECT_CALL(root_goals, push(&root));
    EXPECT_CALL(rules, push_rule(rule{&root, {&goal_0, &goal_1}, 2})).WillOnce(Return(8));
    EXPECT_CALL(tasks, insert_task(&root, 8));
    EXPECT_CALL(answers, insert_answer(&root, 8));
    EXPECT_EQ(sut.open_query(2), 8u);
}
