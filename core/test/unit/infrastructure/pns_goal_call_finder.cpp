#include <unordered_map>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_goal_call_finder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"

using ::testing::IsEmpty;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockNormalize {
    MOCK_METHOD(const expr*, normalize, (framed_expr, uint32_t, (std::unordered_map<uint32_t, uint32_t>&)));
};

struct PnsGoalCallFinderTest : public ::testing::Test {
    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    expr skeleton{expr::functor{.id = 1, .args = {}}};
    expr call{expr::functor{.id = 1, .args = {}}};

    NiceMock<MockGetGoalExpr> exprs;
    StrictMock<MockNormalize> normalizer;
    pns_goal_call_finder<NiceMock<MockGetGoalExpr>, StrictMock<MockNormalize>>
        sut{exprs, normalizer};
};

}

TEST_F(PnsGoalCallFinderTest, ACallIsTheGoalsExpressionWithItsVariablesNumberedFromZero) {
    ON_CALL(exprs, get(&goal)).WillByDefault(Return(framed_expr{&skeleton, 40}));
    EXPECT_CALL(normalizer, normalize(framed_expr{&skeleton, 40}, 0, IsEmpty())).WillOnce(Return(&call));
    EXPECT_EQ(sut.find_call(&goal), &call);
}
