#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/function_evaluator.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Eq;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;
using ::testing::ReturnRef;
using ::testing::SetArgReferee;

namespace {

using matched_t = std::vector<std::optional<framed_expr>>;

struct MockListFunctionCases {
    MOCK_METHOD(const std::vector<function_case>&, list_cases, (uint32_t, size_t), (const));
};

struct MockTryMatch {
    MOCK_METHOD(bool, try_match, (const expr*, framed_expr, matched_t&), (const));
};

struct MockBumpFrame {
    MOCK_METHOD(uint32_t, bump, (uint32_t));
};

struct MockBindPatternVariables {
    MOCK_METHOD(void, bind_pattern_variables, (uint32_t, const matched_t&));
};

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr));
};

struct MockMakeFunctor {
    MOCK_METHOD(const expr*, make_functor, (uint32_t, const std::vector<const expr*>&));
};

struct FunctionEvaluatorTest : public ::testing::Test {
    static constexpr uint32_t k_called = 20;
    static constexpr uint32_t k_caller_frame = 100;
    static constexpr uint32_t k_first_frame = 200;
    static constexpr uint32_t k_second_frame = 300;

    FunctionEvaluatorTest() {
        ON_CALL(functions, list_cases(_, _)).WillByDefault(ReturnRef(no_cases));
        ON_CALL(functions, list_cases(k_called, 1)).WillByDefault(ReturnRef(cases));
        ON_CALL(patterns, try_match(_, _, _)).WillByDefault(Return(false));
        ON_CALL(bindings, whnf(_)).WillByDefault(ReturnArg<0>());
    }

    // The head matches the call, leaving the case's variables standing for matched.
    void match_head(const expr* head, const matched_t& matched) {
        ON_CALL(patterns, try_match(head, framed_expr{&call, k_caller_frame}, _))
            .WillByDefault(DoAll(SetArgReferee<2>(matched), Return(true)));
    }

    expr variable{expr::var{0}};
    expr other_variable{expr::var{1}};
    expr atom{expr::functor{9, {}}};
    expr argument_a{expr::functor{10, {}}};
    expr argument_b{expr::functor{11, {}}};
    expr solver_functor{expr::functor{12, {&argument_a, &argument_b}}};
    expr call{expr::functor{k_called, {&variable}}};
    expr unknown_call{expr::functor{21, {&variable}}};
    expr is_variable{expr::functor{k_is_variable_functor_id, {&variable}}};
    expr is_not_variable{expr::functor{k_not_functor_id, {&is_variable}}};
    expr list{expr::functor{k_cons_functor_id, {&variable, &other_variable}}};
    expr decomposition{expr::functor{k_decompose_functor_id, {&variable, &list}}};
    expr first_head{expr::functor{k_called, {&atom}}};
    expr second_head{expr::functor{k_called, {&variable}}};
    expr nil{expr::functor{k_nil_functor_id, {}}};
    expr name{expr::functor{12, {}}};
    expr rest_b{expr::functor{k_cons_functor_id, {&argument_b, &nil}}};
    expr rest_a{expr::functor{k_cons_functor_id, {&argument_a, &rest_b}}};
    expr name_and_args{expr::functor{k_cons_functor_id, {&name, &rest_a}}};
    framed_expr bound_to{&solver_functor, 7};
    matched_t matched{bound_to};
    std::vector<function_case> no_cases;
    std::vector<function_case> cases;
    NiceMock<MockListFunctionCases> functions;
    NiceMock<MockTryMatch> patterns;
    NiceMock<MockBumpFrame> frames;
    NiceMock<MockBindPatternVariables> binder;
    NiceMock<MockWhnf> bindings;
    NiceMock<MockMakeFunctor> exprs;
    function_evaluator<NiceMock<MockListFunctionCases>, NiceMock<MockTryMatch>, NiceMock<MockBumpFrame>,
                       NiceMock<MockBindPatternVariables>, NiceMock<MockWhnf>, NiceMock<MockMakeFunctor>>
        evaluator{functions, patterns, frames, binder, bindings, exprs};
};

}

TEST_F(FunctionEvaluatorTest, AnUnboundVariableIsAVariable) {
    EXPECT_TRUE(evaluator.holds(&is_variable, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AVariableBoundToAFunctorIsNotAVariable) {
    ON_CALL(bindings, whnf(framed_expr{&variable, k_caller_frame})).WillByDefault(Return(bound_to));
    EXPECT_FALSE(evaluator.holds(&is_variable, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ANegationHoldsWhenWhatItNegatesDoesNot) {
    EXPECT_FALSE(evaluator.holds(&is_not_variable, k_caller_frame));
    ON_CALL(bindings, whnf(framed_expr{&variable, k_caller_frame})).WillByDefault(Return(bound_to));
    EXPECT_TRUE(evaluator.holds(&is_not_variable, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ACallOfAFunctionWithoutCasesDoesNotHold) {
    EXPECT_FALSE(evaluator.holds(&unknown_call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ACallNoHeadMatchesDoesNotHold) {
    cases = {{.head = &first_head, .guard = {}, .body = {}, .var_count = 0}};
    EXPECT_CALL(frames, bump(_)).Times(0);
    EXPECT_FALSE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ACaseWithoutGuardOrBodyHoldsOnceItsHeadMatches) {
    cases = {{.head = &first_head, .guard = {}, .body = {}, .var_count = 0}};
    match_head(&first_head, {});
    EXPECT_TRUE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AMatchedCaseGetsAFrameWhereItsVariablesAreBoundBeforeItsGuardIsEvaluated) {
    cases = {{.head = &second_head, .guard = {&is_variable}, .body = {}, .var_count = 1}};
    match_head(&second_head, matched);
    InSequence in_order;
    EXPECT_CALL(frames, bump(1)).WillOnce(Return(k_first_frame));
    EXPECT_CALL(binder, bind_pattern_variables(k_first_frame, Eq(matched)));
    EXPECT_CALL(bindings, whnf(framed_expr{&variable, k_first_frame}));
    EXPECT_TRUE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ACaseWhoseGuardFailsLeavesTheCallToTheNextCase) {
    cases = {{.head = &first_head, .guard = {&is_not_variable}, .body = {}, .var_count = 1},
             {.head = &second_head, .guard = {}, .body = {}, .var_count = 1}};
    match_head(&first_head, matched);
    match_head(&second_head, matched);
    EXPECT_CALL(frames, bump(1)).WillOnce(Return(k_first_frame)).WillOnce(Return(k_second_frame));
    EXPECT_TRUE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ACaseWhoseGuardHoldsDecidesTheCallEvenIfItsBodyFails) {
    cases = {{.head = &first_head, .guard = {&is_variable}, .body = {&is_not_variable}, .var_count = 1},
             {.head = &second_head, .guard = {}, .body = {}, .var_count = 1}};
    match_head(&first_head, matched);
    match_head(&second_head, matched);
    EXPECT_CALL(frames, bump(1)).WillOnce(Return(k_first_frame));
    EXPECT_FALSE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, ABodyIsEvaluatedInItsCasesFrame) {
    cases = {{.head = &second_head, .guard = {}, .body = {&is_variable}, .var_count = 1}};
    match_head(&second_head, matched);
    ON_CALL(frames, bump(1)).WillByDefault(Return(k_first_frame));
    ON_CALL(bindings, whnf(framed_expr{&variable, k_first_frame})).WillByDefault(Return(bound_to));
    EXPECT_FALSE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AllHoldOnlyIfEachDoes) {
    EXPECT_TRUE(evaluator.holds_all({}, k_caller_frame));
    EXPECT_TRUE(evaluator.holds_all({&is_variable, &is_variable}, k_caller_frame));
    EXPECT_FALSE(evaluator.holds_all({&is_variable, &is_not_variable}, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AVariableCannotBeDecomposed) {
    EXPECT_CALL(binder, bind_pattern_variables(_, _)).Times(0);
    EXPECT_FALSE(evaluator.holds(&decomposition, k_caller_frame));
}

struct FunctionEvaluatorDecomposeTest : public FunctionEvaluatorTest {
    FunctionEvaluatorDecomposeTest() {
        ON_CALL(bindings, whnf(framed_expr{&variable, k_caller_frame})).WillByDefault(Return(bound_to));
        ON_CALL(exprs, make_functor(k_nil_functor_id, std::vector<const expr*>{})).WillByDefault(Return(&nil));
        ON_CALL(exprs, make_functor(12, std::vector<const expr*>{})).WillByDefault(Return(&name));
        ON_CALL(exprs, make_functor(k_cons_functor_id, std::vector<const expr*>{&argument_b, &nil}))
            .WillByDefault(Return(&rest_b));
        ON_CALL(exprs, make_functor(k_cons_functor_id, std::vector<const expr*>{&argument_a, &rest_b}))
            .WillByDefault(Return(&rest_a));
        ON_CALL(exprs, make_functor(k_cons_functor_id, std::vector<const expr*>{&name, &rest_a}))
            .WillByDefault(Return(&name_and_args));
    }

    framed_expr decomposed_variable{&variable, k_caller_frame};
    framed_expr matched_tail{&rest_a, 7};
};

// The decomposed variable has a value, so it stands for itself in the match and is not bound again; the list's other
// variable is new and is bound to what it matched.
TEST_F(FunctionEvaluatorDecomposeTest, TheListOfNameAndArgumentsIsMatchedInTheFunctorsFrameAndNewVariablesAreBound) {
    const matched_t before{decomposed_variable, std::nullopt};
    const matched_t after{decomposed_variable, matched_tail};
    EXPECT_CALL(patterns, try_match(&list, framed_expr{&name_and_args, 7}, Eq(before)))
        .WillOnce(DoAll(SetArgReferee<2>(after), Return(true)));
    EXPECT_CALL(binder, bind_pattern_variables(k_caller_frame, Eq(matched_t{std::nullopt, matched_tail})));
    EXPECT_TRUE(evaluator.holds(&decomposition, k_caller_frame));
}

TEST_F(FunctionEvaluatorDecomposeTest, AListThatDoesNotMatchBindsNothing) {
    EXPECT_CALL(binder, bind_pattern_variables(_, _)).Times(0);
    EXPECT_FALSE(evaluator.holds(&decomposition, k_caller_frame));
}
