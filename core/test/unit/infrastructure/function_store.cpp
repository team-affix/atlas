#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/function_store.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct FunctionStoreTest : public ::testing::Test {
    expr argument{expr::var{0}};
    expr unary_head{expr::functor{5, {&argument}}};
    expr binary_head{expr::functor{5, {&argument, &argument}}};
    expr other_head{expr::functor{6, {&argument}}};
    expr condition{expr::functor{7, {}}};
    function_case first{.head = &unary_head, .guard = {}, .steps = {}, .result = &condition, .var_count = 1};
    function_case second{.head = &unary_head, .guard = {&condition}, .steps = {&condition}, .result = &condition,
                         .var_count = 1};
    function_case binary{.head = &binary_head, .guard = {}, .steps = {}, .result = &condition, .var_count = 1};
    function_case other{.head = &other_head, .guard = {}, .steps = {}, .result = &condition, .var_count = 1};
    function_store stored;
};

}

TEST_F(FunctionStoreTest, AFunctionNeverPushedHasNoCases) {
    EXPECT_THAT(stored.list_cases(5, 1), IsEmpty());
}

TEST_F(FunctionStoreTest, CasesAreListedInTheOrderTheyWerePushed) {
    stored.push(first);
    stored.push(second);
    EXPECT_THAT(stored.list_cases(5, 1), ElementsAre(first, second));
}

TEST_F(FunctionStoreTest, AFunctionIsKnownByItsFunctorAndArgumentCount) {
    stored.push(first);
    stored.push(binary);
    stored.push(other);
    EXPECT_THAT(stored.list_cases(5, 1), ElementsAre(first));
    EXPECT_THAT(stored.list_cases(5, 2), ElementsAre(binary));
    EXPECT_THAT(stored.list_cases(6, 1), ElementsAre(other));
    EXPECT_THAT(stored.list_cases(6, 2), IsEmpty());
}

TEST_F(FunctionStoreTest, CasesOfOneFunctionStayInOrderWhenOthersArePushedBetween) {
    stored.push(first);
    stored.push(other);
    stored.push(second);
    EXPECT_THAT(stored.list_cases(5, 1), ElementsAre(first, second));
}
