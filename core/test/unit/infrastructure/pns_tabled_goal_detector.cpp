#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_tabled_goal_detector.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockIsTabledFunctor {
    MOCK_METHOD(bool, is_tabled_functor, (uint32_t), (const));
};

struct PnsTabledGoalDetectorTest : public ::testing::Test {
    PnsTabledGoalDetectorTest() {
        ON_CALL(functors, is_tabled_functor(3)).WillByDefault(Return(true));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    expr tabled{expr::functor{.id = 3, .args = {}}};
    expr untabled{expr::functor{.id = 4, .args = {}}};
    expr variable{expr::var{.index = 0}};

    NiceMock<MockGetGoalExpr> exprs;
    NiceMock<MockIsTabledFunctor> functors;
    pns_tabled_goal_detector<NiceMock<MockGetGoalExpr>, NiceMock<MockIsTabledFunctor>>
        sut{exprs, functors};
};

}

TEST_F(PnsTabledGoalDetectorTest, TheRootGoalIsAlwaysTabled) {
    EXPECT_TRUE(sut.is_tabled(&root_goal));
}

TEST_F(PnsTabledGoalDetectorTest, AGoalOfATaskIsNeverTabled) {
    ON_CALL(exprs, get(&task_goal)).WillByDefault(Return(framed_expr{&tabled, 0}));
    EXPECT_FALSE(sut.is_tabled(&task_goal));
}

TEST_F(PnsTabledGoalDetectorTest, ADeeperGoalIsTabledIfItsFunctorIs) {
    ON_CALL(exprs, get(&goal)).WillByDefault(Return(framed_expr{&tabled, 0}));
    EXPECT_TRUE(sut.is_tabled(&goal));
    ON_CALL(exprs, get(&goal)).WillByDefault(Return(framed_expr{&untabled, 0}));
    EXPECT_FALSE(sut.is_tabled(&goal));
}

TEST_F(PnsTabledGoalDetectorTest, AGoalThatIsAVariableIsNotTabled) {
    ON_CALL(exprs, get(&goal)).WillByDefault(Return(framed_expr{&variable, 0}));
    EXPECT_FALSE(sut.is_tabled(&goal));
}
