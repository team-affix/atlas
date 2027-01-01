#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_growth_reward.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockIsQuerySolution {
    MOCK_METHOD(bool, is_query_solution, (), (const));
};

struct MockGetSolutionReward {
    MOCK_METHOD(double, solution_reward, (), (const));
};

struct MockFindTaskNode {
    MOCK_METHOD(const pns_path*, find_task_node, (), (const));
};

struct MockGetCall {
    MOCK_METHOD(const expr*, get_call, (rule_id), (const));
};

struct MockGetAnswers {
    MOCK_METHOD(const std::vector<rule_id>&, get_answers, (const expr*), (const));
};

struct PnsTableGrowthRewardTest : public ::testing::Test {
    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path task_node{.parent = nullptr, .resolution = &task, .depth = 1};
    expr call{expr::functor{.id = 1, .args = {}}};
    std::vector<rule_id> found{5, 6, 7};

    NiceMock<MockIsQuerySolution> query;
    NiceMock<MockGetSolutionReward> rewards;
    NiceMock<MockFindTaskNode> tasks;
    NiceMock<MockGetCall> calls;
    NiceMock<MockGetAnswers> answers;
    pns_table_growth_reward<NiceMock<MockIsQuerySolution>, NiceMock<MockGetSolutionReward>,
                            NiceMock<MockFindTaskNode>, NiceMock<MockGetCall>, NiceMock<MockGetAnswers>>
        sut{query, rewards, tasks, calls, answers};
};

}

TEST_F(PnsTableGrowthRewardTest, AQuerySolutionEarnsTheSolversReward) {
    ON_CALL(query, is_query_solution()).WillByDefault(Return(true));
    ON_CALL(rewards, solution_reward()).WillByDefault(Return(2.5));
    EXPECT_EQ(sut.solution_reward(), 2.5);
}

TEST_F(PnsTableGrowthRewardTest, ATablesSolutionEarnsLessTheMoreAnswersItHolds) {
    ON_CALL(tasks, find_task_node()).WillByDefault(Return(&task_node));
    ON_CALL(calls, get_call(9)).WillByDefault(Return(&call));
    ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(found));
    EXPECT_EQ(sut.solution_reward(), -3.0);
}
