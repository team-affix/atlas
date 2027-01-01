#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_query_solution_detector.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindTaskNode {
    MOCK_METHOD(const pns_path*, find_task_node, (), (const));
};

struct PnsQuerySolutionDetectorTest : public ::testing::Test {
    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    resolution_lineage other_task{.parent = &root_goal, .idx = 10};
    pns_path query_node{.parent = nullptr, .resolution = &task, .depth = 1};
    pns_path table_node{.parent = nullptr, .resolution = &other_task, .depth = 1};

    NiceMock<MockFindTaskNode> tasks;
    pns_query_solution_detector<NiceMock<MockFindTaskNode>>
        sut{tasks, 9};
};

}

TEST_F(PnsQuerySolutionDetectorTest, OnlyAPathInTheQuerysTaskSolvesTheQuery) {
    ON_CALL(tasks, find_task_node()).WillByDefault(Return(&query_node));
    EXPECT_TRUE(sut.is_query_solution());
    ON_CALL(tasks, find_task_node()).WillByDefault(Return(&table_node));
    EXPECT_FALSE(sut.is_query_solution());
}
