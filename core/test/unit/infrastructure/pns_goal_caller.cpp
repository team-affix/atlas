#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_goal_caller.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockFindCall {
    MOCK_METHOD(const expr*, find_call, (const goal_lineage*));
};

struct MockOpenTable {
    MOCK_METHOD(void, open_table, (const expr*));
};

struct MockGetAnswers {
    MOCK_METHOD(const std::vector<rule_id>&, get_answers, (const expr*), (const));
};

struct MockRecordTableRead {
    MOCK_METHOD(void, record_table_read, (const goal_lineage*, pns_table_read));
};

struct MockCountVars {
    MOCK_METHOD(uint32_t, count_vars, (const expr*), (const));
};

struct MockBumpFrameAllocator {
    MOCK_METHOD(uint32_t, bump, (uint32_t));
};

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockAddClash {
    MOCK_METHOD(void, add_clash, (const goal_lineage*, pns_clash));
};

struct MockEliminateCandidates {
    MOCK_METHOD(void, eliminate_candidates, (const goal_lineage*));
};

struct PnsGoalCallerTest : public ::testing::Test {
    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    expr skeleton{expr::functor{.id = 1, .args = {}}};
    expr call{expr::functor{.id = 1, .args = {}}};
    std::vector<rule_id> found{5, 6, 7};

    NiceMock<MockFindCall> calls;
    StrictMock<MockOpenTable> tables;
    NiceMock<MockGetAnswers> answers;
    StrictMock<MockRecordTableRead> reads;
    NiceMock<MockCountVars> var_counts;
    StrictMock<MockBumpFrameAllocator> frames;
    NiceMock<MockGetGoalExpr> exprs;
    NiceMock<MockGetCurrentPath> cursor;
    StrictMock<MockAddClash> clashes;
    StrictMock<MockEliminateCandidates> candidates;
    pns_goal_caller<NiceMock<MockFindCall>, StrictMock<MockOpenTable>, NiceMock<MockGetAnswers>,
                    StrictMock<MockRecordTableRead>, NiceMock<MockCountVars>,
                    StrictMock<MockBumpFrameAllocator>, NiceMock<MockGetGoalExpr>, NiceMock<MockGetCurrentPath>,
                    StrictMock<MockAddClash>, StrictMock<MockEliminateCandidates>>
        sut{calls, tables, answers, reads, var_counts, frames, exprs, cursor, clashes, candidates};
};

}

TEST_F(PnsGoalCallerTest, CallingOpensTheTableRecordsTheReadBlamesTheBindingsAndDropsTheRules) {
    ON_CALL(calls, find_call(&goal)).WillByDefault(Return(&call));
    ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(found));
    ON_CALL(var_counts, count_vars(&call)).WillByDefault(Return(2));
    ON_CALL(exprs, get(&goal)).WillByDefault(Return(framed_expr{&skeleton, 10}));
    ON_CALL(cursor, current()).WillByDefault(Return(&node));
    InSequence order;
    EXPECT_CALL(tables, open_table(&call));
    EXPECT_CALL(reads, record_table_read(&goal, (pns_table_read{.call = &call, .answer_count = 3})));
    EXPECT_CALL(frames, bump(2)).WillOnce(Return(50));
    EXPECT_CALL(clashes, add_clash(&goal, (pns_clash{
        .unification = {.goal = framed_expr{&skeleton, 10}, .head = framed_expr{&call, 50}}, .node = &node})));
    EXPECT_CALL(candidates, eliminate_candidates(&goal));
    sut.call_goal(&goal);
}
