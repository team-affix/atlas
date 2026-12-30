#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_opener.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/rule.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindTask {
    MOCK_METHOD(std::optional<rule_id>, find_task, (const expr*), (const));
};

struct MockCountVars {
    MOCK_METHOD(uint32_t, count_vars, (const expr*), (const));
};

struct MockMakeVar {
    MOCK_METHOD(const expr*, make_var, (uint32_t));
};

struct MockMakeFunctor {
    MOCK_METHOD(const expr*, make_functor, (uint32_t, std::vector<const expr*>));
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

struct PnsTableOpenerTest : public ::testing::Test {
    expr var_0{expr::var{.index = 0}};
    expr var_1{expr::var{.index = 1}};
    expr var_2{expr::var{.index = 2}};
    expr root{expr::functor{.id = k_task_functor_id, .args = {}}};
    expr head{expr::functor{.id = k_task_functor_id, .args = {&var_2}}};
    expr call{expr::functor{.id = 1, .args = {&var_0, &var_1}}};

    NiceMock<MockFindTask> known_tasks;
    NiceMock<MockCountVars> var_counts;
    NiceMock<MockMakeVar> vars;
    NiceMock<MockMakeFunctor> functors;
    StrictMock<MockPushRule> rules;
    StrictMock<MockInsertTask> tasks;
    StrictMock<MockInsertAnswer> answers;
    pns_table_opener<NiceMock<MockFindTask>, NiceMock<MockCountVars>, NiceMock<MockMakeVar>,
                     NiceMock<MockMakeFunctor>, StrictMock<MockPushRule>, StrictMock<MockInsertTask>,
                     StrictMock<MockInsertAnswer>>
        sut{known_tasks, var_counts, vars, functors, rules, tasks, answers, 1};
};

}

TEST_F(PnsTableOpenerTest, AnOpenTableIsLeftAlone) {
    ON_CALL(known_tasks, find_task(&call)).WillByDefault(Return(std::optional<rule_id>{4}));
    sut.open_table(&call);
}

TEST_F(PnsTableOpenerTest, ANewTablesTaskProvesTheCallAndSharesNoVariableWithIt) {
    ON_CALL(known_tasks, find_task(&call)).WillByDefault(Return(std::nullopt));
    ON_CALL(var_counts, count_vars(&call)).WillByDefault(Return(2));
    ON_CALL(vars, make_var(0)).WillByDefault(Return(&var_0));
    ON_CALL(vars, make_var(2)).WillByDefault(Return(&var_2));
    ON_CALL(functors, make_functor(k_task_functor_id, std::vector<const expr*>{&var_0})).WillByDefault(Return(&root));
    ON_CALL(functors, make_functor(k_task_functor_id, std::vector<const expr*>{&var_2})).WillByDefault(Return(&head));
    EXPECT_CALL(rules, push_rule(rule{&head, {&call}, 3})).WillOnce(Return(8));
    EXPECT_CALL(tasks, insert_task(&call, 8));
    EXPECT_CALL(answers, insert_answer(&root, 8));
    sut.open_table(&call);
}
