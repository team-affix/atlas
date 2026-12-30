#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_query_completion_detector.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::_;

namespace {

struct MockFindTask {
    MOCK_METHOD(std::optional<rule_id>, find_task, (const expr*), (const));
};

struct MockFindResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, find_resolution_lineage, (const goal_lineage*, rule_id), (const));
};

struct MockFindPath {
    MOCK_METHOD(const pns_path*, find_path, (const pns_path*, const resolution_lineage*), (const));
};

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

struct MockGetTableReads {
    MOCK_METHOD(const std::vector<pns_table_read>&, get_table_reads, (const pns_path*), (const));
};

struct MockGetRootGoalExpr {
    MOCK_METHOD(const expr*, get, (size_t), (const));
};

struct PnsQueryCompletionDetectorTest : public ::testing::Test {
    PnsQueryCompletionDetectorTest() {
        ON_CALL(root_exprs, get(0)).WillByDefault(Return(&root));
        ON_CALL(tasks, find_task(&root)).WillByDefault(Return(std::optional<rule_id>{7}));
        ON_CALL(tasks, find_task(&call)).WillByDefault(Return(std::optional<rule_id>{8}));
        ON_CALL(tasks, find_task(&other_call)).WillByDefault(Return(std::optional<rule_id>{9}));
        ON_CALL(lineages, find_resolution_lineage(&root_goal, 7)).WillByDefault(Return(&query));
        ON_CALL(lineages, find_resolution_lineage(&root_goal, 8)).WillByDefault(Return(&task));
        ON_CALL(lineages, find_resolution_lineage(&root_goal, 9)).WillByDefault(Return(&other_task));
        ON_CALL(paths, find_path(nullptr, &query)).WillByDefault(Return(&query_node));
        ON_CALL(paths, find_path(nullptr, &task)).WillByDefault(Return(&task_node));
        ON_CALL(paths, find_path(nullptr, &other_task)).WillByDefault(Return(&other_task_node));
        ON_CALL(nogoods, find_nogood(&query_node)).WillByDefault(Return(&reasons));
        ON_CALL(nogood_reads, get_table_reads(_)).WillByDefault(ReturnRef(no_reads));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    expr root{expr::functor{.id = 0, .args = {}}};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    resolution_lineage query{.parent = &root_goal, .idx = 7};
    resolution_lineage task{.parent = &root_goal, .idx = 8};
    resolution_lineage other_task{.parent = &root_goal, .idx = 9};
    pns_path query_node{.parent = nullptr, .resolution = &query, .depth = 1};
    pns_path task_node{.parent = nullptr, .resolution = &task, .depth = 1};
    pns_path other_task_node{.parent = nullptr, .resolution = &other_task, .depth = 1};
    pns_conflict_set reasons;
    std::vector<pns_table_read> no_reads;
    std::vector<pns_table_read> reads_call{{.call = &call, .answer_count = 0}};
    std::vector<pns_table_read> reads_other_call{{.call = &other_call, .answer_count = 0}};

    NiceMock<MockFindTask> tasks;
    NiceMock<MockFindResolutionLineage> lineages;
    NiceMock<MockFindPath> paths;
    NiceMock<MockFindNogood> nogoods;
    NiceMock<MockGetTableReads> nogood_reads;
    NiceMock<MockGetRootGoalExpr> root_exprs;
    pns_query_completion_detector<NiceMock<MockFindTask>, NiceMock<MockFindResolutionLineage>,
                                  NiceMock<MockFindPath>, NiceMock<MockFindNogood>, NiceMock<MockGetTableReads>,
                                  NiceMock<MockGetRootGoalExpr>>
        sut{tasks, lineages, paths, nogoods, nogood_reads, root_exprs};
};

}

TEST_F(PnsQueryCompletionDetectorTest, AQueryStillOpenIsNotComplete) {
    ON_CALL(nogoods, find_nogood(&query_node)).WillByDefault(Return(nullptr));
    EXPECT_FALSE(sut.is_complete(&root_goal));
}

TEST_F(PnsQueryCompletionDetectorTest, AFailedQueryThatReadNoTableIsComplete) {
    EXPECT_TRUE(sut.is_complete(&root_goal));
}

TEST_F(PnsQueryCompletionDetectorTest, AFailedQueryWaitsForATableItReadThatIsStillOpen) {
    ON_CALL(nogood_reads, get_table_reads(&query_node)).WillByDefault(ReturnRef(reads_call));
    EXPECT_FALSE(sut.is_complete(&root_goal));
}

TEST_F(PnsQueryCompletionDetectorTest, AFailedQueryWaitsForTablesReadByItsTables) {
    ON_CALL(nogood_reads, get_table_reads(&query_node)).WillByDefault(ReturnRef(reads_call));
    ON_CALL(nogood_reads, get_table_reads(&task_node)).WillByDefault(ReturnRef(reads_other_call));
    ON_CALL(nogoods, find_nogood(&task_node)).WillByDefault(Return(&reasons));
    EXPECT_FALSE(sut.is_complete(&root_goal));
    ON_CALL(nogoods, find_nogood(&other_task_node)).WillByDefault(Return(&reasons));
    EXPECT_TRUE(sut.is_complete(&root_goal));
}

TEST_F(PnsQueryCompletionDetectorTest, FailedTablesThatReadEachOtherAreComplete) {
    ON_CALL(nogood_reads, get_table_reads(&query_node)).WillByDefault(ReturnRef(reads_call));
    ON_CALL(nogood_reads, get_table_reads(&task_node)).WillByDefault(ReturnRef(reads_other_call));
    ON_CALL(nogood_reads, get_table_reads(&other_task_node)).WillByDefault(ReturnRef(reads_call));
    ON_CALL(nogoods, find_nogood(&task_node)).WillByDefault(Return(&reasons));
    ON_CALL(nogoods, find_nogood(&other_task_node)).WillByDefault(Return(&reasons));
    EXPECT_TRUE(sut.is_complete(&root_goal));
}

TEST_F(PnsQueryCompletionDetectorTest, ATableWhoseTaskWasNeverTriedIsNotComplete) {
    ON_CALL(nogood_reads, get_table_reads(&query_node)).WillByDefault(ReturnRef(reads_call));
    ON_CALL(lineages, find_resolution_lineage(&root_goal, 8)).WillByDefault(Return(nullptr));
    EXPECT_FALSE(sut.is_complete(&root_goal));
}
