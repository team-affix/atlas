#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/rollback_unifier.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::ByMove;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockUnify {
    MOCK_METHOD((coroutine<uint32_t, bool>), unify, (framed_expr, framed_expr));
};

struct MockCountBindings {
    MOCK_METHOD(size_t, count_bindings, (), (const));
};

struct MockTrimBindings {
    MOCK_METHOD(void, trim_bindings, (size_t));
};

coroutine<uint32_t, bool> failed_unification_binding_one_var() {
    co_yield 9u;
    co_return false;
}

coroutine<uint32_t, bool> successful_unification_binding_two_vars() {
    co_yield 9u;
    co_yield 10u;
    co_return true;
}

struct RollbackUnifierTest : public ::testing::Test {
    RollbackUnifierTest() {
        ON_CALL(counter, count_bindings()).WillByDefault(Return(5));
    }

    expr left{expr::var{0}};
    expr right{expr::functor{1, {}}};
    NiceMock<MockUnify> real_unifier;
    NiceMock<MockCountBindings> counter;
    NiceMock<MockTrimBindings> trimmer;
    rollback_unifier<NiceMock<MockUnify>, NiceMock<MockCountBindings>, NiceMock<MockTrimBindings>> unifier{
        real_unifier, counter, trimmer};
};

}

TEST_F(RollbackUnifierTest, AUnificationThatSucceedsIsRunToItsEndAndKeepsItsBindings) {
    EXPECT_CALL(real_unifier, unify(framed_expr{&left, 3}, framed_expr{&right, 4}))
        .WillOnce(Return(ByMove(successful_unification_binding_two_vars())));
    EXPECT_CALL(trimmer, trim_bindings(_)).Times(0);
    EXPECT_TRUE(unifier.try_unify({&left, 3}, {&right, 4}));
}

TEST_F(RollbackUnifierTest, AUnificationThatFailsHasItsBindingsTakenBack) {
    EXPECT_CALL(real_unifier, unify(framed_expr{&left, 3}, framed_expr{&right, 4}))
        .WillOnce(Return(ByMove(failed_unification_binding_one_var())));
    EXPECT_CALL(trimmer, trim_bindings(5));
    EXPECT_FALSE(unifier.try_unify({&left, 3}, {&right, 4}));
}
