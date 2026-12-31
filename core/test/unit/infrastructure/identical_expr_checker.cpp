#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/identical_expr_checker.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;

namespace {

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr));
};

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct IdenticalExprCheckerTest : public ::testing::Test {
    IdenticalExprCheckerTest() { ON_CALL(bindings, whnf(_)).WillByDefault(ReturnArg<0>()); }

    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr atom_a{expr::functor{2, {}}};
    expr other_atom_a{expr::functor{2, {}}};
    expr atom_b{expr::functor{3, {}}};
    expr f_x{expr::functor{4, {&x}}};
    expr f_a{expr::functor{4, {&atom_a}}};
    expr f_other_a{expr::functor{4, {&other_atom_a}}};
    expr f_b{expr::functor{4, {&atom_b}}};
    expr f_a_a{expr::functor{4, {&atom_a, &atom_a}}};
    NiceMock<MockWhnf> bindings;
    NiceMock<MockGlobalize> globalizer;
    identical_expr_checker<NiceMock<MockWhnf>, NiceMock<MockGlobalize>> checker{bindings, globalizer};
};

}

TEST_F(IdenticalExprCheckerTest, ATermIsItselfWithoutBeingLookedAt) {
    EXPECT_CALL(bindings, whnf(_)).Times(0);
    EXPECT_TRUE(checker.identical({&f_x, 4}, {&f_x, 4}));
}

TEST_F(IdenticalExprCheckerTest, TermsBuiltAlikeAreIdenticalInAnyFrame) {
    EXPECT_TRUE(checker.identical({&f_a, 4}, {&f_other_a, 9}));
}

TEST_F(IdenticalExprCheckerTest, AnotherFunctorArityOrArgumentIsAnotherTerm) {
    EXPECT_FALSE(checker.identical({&atom_a, 0}, {&atom_b, 0}));
    EXPECT_FALSE(checker.identical({&f_a, 0}, {&f_a_a, 0}));
    EXPECT_FALSE(checker.identical({&f_a, 0}, {&f_b, 0}));
}

TEST_F(IdenticalExprCheckerTest, UnboundVariablesAreIdenticalOnlyIfTheyAreOneVariable) {
    ON_CALL(globalizer, globalize(4, 1)).WillByDefault(Return(5));
    ON_CALL(globalizer, globalize(5, 0)).WillByDefault(Return(5));
    ON_CALL(globalizer, globalize(9, 0)).WillByDefault(Return(9));
    EXPECT_TRUE(checker.identical({&y, 4}, {&x, 5}));
    EXPECT_FALSE(checker.identical({&y, 4}, {&x, 9}));
}

TEST_F(IdenticalExprCheckerTest, AnUnboundVariableIsNoOtherTerm) {
    EXPECT_FALSE(checker.identical({&x, 4}, {&atom_a, 4}));
    EXPECT_FALSE(checker.identical({&atom_a, 4}, {&x, 4}));
}

TEST_F(IdenticalExprCheckerTest, ABoundVariableIsWhatItIsBoundToInItsOwnFrame) {
    EXPECT_CALL(bindings, whnf(framed_expr{&y, 4})).WillOnce(Return(framed_expr{&f_x, 7}));
    EXPECT_CALL(bindings, whnf(framed_expr{&f_a, 0})).WillOnce(Return(framed_expr{&f_a, 0}));
    EXPECT_CALL(bindings, whnf(framed_expr{&x, 7})).WillOnce(Return(framed_expr{&atom_a, 0}));
    EXPECT_CALL(bindings, whnf(framed_expr{&atom_a, 0})).WillOnce(Return(framed_expr{&atom_a, 0}));
    EXPECT_TRUE(checker.identical({&y, 4}, {&f_a, 0}));
}
