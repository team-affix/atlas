// Integration: opening the query and tables, and recording answers in them, over the real expression pool, normalizer
// and table stores. Which goals share a table, and which answers count as new, depends on real interning.

#include <cstdint>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/expr_var_counter.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/normalizer.hpp"
#include "infrastructure/pns_answer_recorder.hpp"
#include "infrastructure/pns_generated_rules.hpp"
#include "infrastructure/pns_goal_call_finder.hpp"
#include "infrastructure/pns_known_answers.hpp"
#include "infrastructure/pns_query_opener.hpp"
#include "infrastructure/pns_resolution_unifications.hpp"
#include "infrastructure/pns_table_answers.hpp"
#include "infrastructure/pns_table_opener.hpp"
#include "infrastructure/pns_table_tasks.hpp"

using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SizeIs;

namespace {

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockFindTaskNode {
    MOCK_METHOD(const pns_path*, find_task_node, (), (const));
};

struct PnsTableFillingIntegrationTest : public ::testing::Test {
    static constexpr uint32_t k_path = 5;
    static constexpr uint32_t k_a = 6;
    static constexpr uint32_t k_b = 7;

    using bind_map_t = dbuct_bind_map<globalizer>;
    using normalizer_t = normalizer<globalizer, expr_pool, expr_pool, bind_map_t>;

    PnsTableFillingIntegrationTest() {
        user_goals.push(path(pool.make_var(0), pool.make_var(1)));
        query = queries.open_query(2);
    }

    const expr* path(const expr* from, const expr* to) {
        return pool.make_functor(k_path, {from, to});
    }

    const expr* find_call(const expr* skeleton, uint32_t frame_offset) {
        ON_CALL(goal_exprs, get(&goal)).WillByDefault(Return(framed_expr{skeleton, frame_offset}));
        return calls.find_call(&goal);
    }

    // Points the recorder at a table's task whose rule was activated at frame_offset.
    void enter_task(const expr* call, uint32_t frame_offset) {
        task_lineage = resolution_lineage{.parent = &root_goal, .idx = tasks.find_task(call).value()};
        const rule* task = rules.get_generated_rule(task_lineage.idx);
        unifications.record_unification(&task_node, pns_resolution_unification{
            .goal = framed_expr{root_goals.get(0), 0}, .head = framed_expr{task->head, frame_offset}});
        ON_CALL(task_nodes, find_task_node()).WillByDefault(Return(&task_node));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    goal_lineage goal{.parent = nullptr, .idx = 1};
    resolution_lineage task_lineage{.parent = &root_goal, .idx = 0};
    pns_path task_node{.parent = nullptr, .resolution = &task_lineage, .depth = 1};
    expr_pool pool;
    globalizer globalize;
    bind_map_t bindings{globalize};
    normalizer_t normalize{globalize, pool, pool, bindings};
    expr_var_counter var_counter;
    initial_goal_exprs user_goals;
    initial_goal_exprs root_goals;
    pns_generated_rules rules;
    pns_table_tasks tasks;
    pns_table_answers answers;
    pns_known_answers known;
    pns_resolution_unifications unifications;
    NiceMock<MockGetGoalExpr> goal_exprs;
    NiceMock<MockFindTaskNode> task_nodes;
    pns_query_opener<expr_pool, expr_pool, initial_goal_exprs, initial_goal_exprs, initial_goal_exprs,
                     pns_generated_rules, pns_table_tasks, pns_table_answers>
        queries{pool, pool, user_goals, user_goals, root_goals, rules, tasks, answers};
    pns_table_opener<pns_table_tasks, expr_var_counter, expr_pool, expr_pool, pns_generated_rules, pns_table_tasks,
                     pns_table_answers>
        tables{tasks, var_counter, pool, pool, rules, tasks, answers, 2};
    pns_goal_call_finder<NiceMock<MockGetGoalExpr>, normalizer_t> calls{goal_exprs, normalize};
    pns_answer_recorder<NiceMock<MockFindTaskNode>, pns_table_tasks, pns_resolution_unifications, normalizer_t,
                        pns_known_answers, pns_known_answers, pns_generated_rules, pns_table_answers>
        recorder{task_nodes, tasks, unifications, normalize, known, known, rules, answers};
    rule_id query;
};

}

TEST_F(PnsTableFillingIntegrationTest, TheQueryAndEveryTablesTaskAreAnswersOfTheRootGoal) {
    const expr* call = find_call(path(pool.make_functor(k_a, {}), pool.make_var(3)), 20);
    tables.open_table(call);
    EXPECT_THAT(answers.get_answers(root_goals.get(0)), ElementsAre(query, tasks.find_task(call).value()));
}

TEST_F(PnsTableFillingIntegrationTest, GoalsEqualUpToRenamingAndBindingShareOneTable) {
    const expr* a = pool.make_functor(k_a, {});
    const expr* from_binding = path(pool.make_var(0), pool.make_var(1));
    bindings.bind(globalize.globalize(40, 0), framed_expr{a, 0});
    const expr* bound = find_call(from_binding, 40);
    const expr* written = find_call(path(a, pool.make_var(8)), 60);
    EXPECT_EQ(bound, written);
    tables.open_table(bound);
    tables.open_table(written);
    EXPECT_THAT(answers.get_answers(root_goals.get(0)), SizeIs(2));
}

TEST_F(PnsTableFillingIntegrationTest, GoalsWithDifferentRepeatedVariablesHaveDifferentTables) {
    EXPECT_NE(find_call(path(pool.make_var(0), pool.make_var(0)), 20),
              find_call(path(pool.make_var(0), pool.make_var(1)), 20));
}

TEST_F(PnsTableFillingIntegrationTest, ATaskSolvedTwiceWithTheSameBindingsGivesOneFact) {
    const expr* a = pool.make_functor(k_a, {});
    const expr* b = pool.make_functor(k_b, {});
    const expr* call = find_call(path(a, pool.make_var(0)), 20);
    tables.open_table(call);
    enter_task(call, 100);
    for (size_t proof = 0; proof < 2; ++proof) {
        bindings.push_frame();
        bindings.bind(globalize.globalize(100, 0), framed_expr{b, 0});
        recorder.record_answer();
        bindings.pop_frame();
    }
    ASSERT_THAT(answers.get_answers(call), SizeIs(1));
    EXPECT_EQ(*rules.get_generated_rule(answers.get_answers(call)[0]), (rule{path(a, b), {}, 0}));
}

TEST_F(PnsTableFillingIntegrationTest, AnAnswerThatLeavesAVariableOpenIsAFactWithThatVariable) {
    const expr* call = find_call(path(pool.make_var(0), pool.make_var(1)), 20);
    tables.open_table(call);
    enter_task(call, 100);
    bindings.bind(globalize.globalize(100, 1), framed_expr{pool.make_var(0), 100});
    recorder.record_answer();
    ASSERT_THAT(answers.get_answers(call), SizeIs(1));
    EXPECT_EQ(*rules.get_generated_rule(answers.get_answers(call)[0]),
              (rule{path(pool.make_var(0), pool.make_var(0)), {}, 1}));
}
