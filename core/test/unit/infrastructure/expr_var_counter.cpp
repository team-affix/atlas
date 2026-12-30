#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/expr_var_counter.hpp"
#include "value_objects/expr.hpp"

namespace {

struct ExprVarCounterTest : public ::testing::Test {
    expr var_0{expr::var{.index = 0}};
    expr var_3{expr::var{.index = 3}};
    expr atom{expr::functor{.id = 1, .args = {}}};
    expr nested{expr::functor{.id = 2, .args = {&atom, &var_3}}};
    expr outer{expr::functor{.id = 2, .args = {&nested, &var_0}}};
    expr_var_counter counter;
};

}

TEST_F(ExprVarCounterTest, AGroundExpressionNeedsNoVariables) {
    EXPECT_EQ(counter.count_vars(&atom), 0u);
}

TEST_F(ExprVarCounterTest, TheCountIsOneMoreThanTheHighestIndexAtAnyDepth) {
    EXPECT_EQ(counter.count_vars(&var_0), 1u);
    EXPECT_EQ(counter.count_vars(&outer), 4u);
}
