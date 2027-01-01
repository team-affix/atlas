#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/function_evaluator.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Eq;
using ::testing::InSequence;
using ::testing::Invoke;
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

struct MockMakeVar {
    MOCK_METHOD(const expr*, make_var, (uint32_t));
};

struct MockUnify {
    MOCK_METHOD((coroutine<uint32_t, bool>), unify, (framed_expr, framed_expr));
};

struct MockOpenBindingLayer {
    MOCK_METHOD(size_t, open_layer, ());
};

struct MockDropBindingLayers {
    MOCK_METHOD(void, drop_layers, (size_t));
};

// A unification that binds a variable and then succeeds.
coroutine<uint32_t, bool> unified(framed_expr, framed_expr) {
    co_yield 9u;
    co_return true;
}

// A unification that binds a variable and then fails.
coroutine<uint32_t, bool> clashed(framed_expr, framed_expr) {
    co_yield 9u;
    co_return false;
}

struct FunctionEvaluatorTest : public ::testing::Test {
    static constexpr uint32_t k_called = 20;
    static constexpr uint32_t k_caller_frame = 100;
    static constexpr uint32_t k_first_frame = 200;
    static constexpr uint32_t k_second_frame = 300;
    static constexpr size_t k_layer_count = 5;

    FunctionEvaluatorTest() {
        ON_CALL(functions, list_cases(_, _)).WillByDefault(ReturnRef(no_cases));
        ON_CALL(functions, list_cases(k_called, 1)).WillByDefault(ReturnRef(cases));
        ON_CALL(patterns, try_match(_, _, _)).WillByDefault(Return(false));
        ON_CALL(bindings, whnf(_)).WillByDefault(ReturnArg<0>());
        ON_CALL(unifier, unify(_, _)).WillByDefault(Invoke(clashed));
        ON_CALL(layer_opener, open_layer()).WillByDefault(Return(k_layer_count));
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
    expr unification{expr::functor{k_unify_functor_id, {&variable, &atom}}};
    expr no_unification{expr::functor{k_not_functor_id, {&unification}}};
    expr list{expr::functor{k_cons_functor_id, {&variable, &other_variable}}};
    expr decomposition{expr::functor{k_decompose_functor_id, {&variable, &list}}};
    expr first_head{expr::functor{k_called, {&atom}}};
    expr second_head{expr::functor{k_called, {&variable}}};
    expr nil{expr::functor{k_nil_functor_id, {}}};
    expr name{expr::functor{12, {}}};
    expr rest_b{expr::functor{k_cons_functor_id, {&argument_b, &nil}}};
    expr rest_a{expr::functor{k_cons_functor_id, {&argument_a, &rest_b}}};
    expr name_and_args{expr::functor{k_cons_functor_id, {&name, &rest_a}}};
    expr open_rest{expr::functor{k_cons_functor_id, {&argument_a, &other_variable}}};
    expr open_list{expr::functor{k_cons_functor_id, {&name, &open_rest}}};
    expr composition{expr::functor{k_decompose_functor_id, {&variable, &open_list}}};
    expr functor_named_list{expr::functor{k_cons_functor_id, {&solver_functor, &nil}}};
    expr composition_named_by_functor{expr::functor{k_decompose_functor_id, {&variable, &functor_named_list}}};
    expr composition_from_atom{expr::functor{k_decompose_functor_id, {&variable, &atom}}};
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
    NiceMock<MockMakeVar> variables;
    NiceMock<MockUnify> unifier;
    NiceMock<MockOpenBindingLayer> layer_opener;
    NiceMock<MockDropBindingLayers> layer_dropper;
    function_evaluator<NiceMock<MockListFunctionCases>, NiceMock<MockTryMatch>, NiceMock<MockBumpFrame>,
                       NiceMock<MockBindPatternVariables>, NiceMock<MockWhnf>, NiceMock<MockMakeFunctor>,
                       NiceMock<MockMakeVar>, NiceMock<MockUnify>, NiceMock<MockOpenBindingLayer>,
                       NiceMock<MockDropBindingLayers>>
        evaluator{functions, patterns, frames, binder, bindings, exprs, variables, unifier, layer_opener,
                  layer_dropper};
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

TEST_F(FunctionEvaluatorTest, WhatANegatedConditionBoundIsTakenBackWhetherItHeldOrNot) {
    EXPECT_CALL(layer_dropper, drop_layers(k_layer_count)).Times(2);
    EXPECT_TRUE(evaluator.holds(&no_unification, k_caller_frame));
    ON_CALL(unifier, unify(_, _)).WillByDefault(Invoke(unified));
    EXPECT_FALSE(evaluator.holds(&no_unification, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AUnificationUnifiesItsTwoSidesInTheFrameOfItsLine) {
    EXPECT_CALL(unifier, unify(framed_expr{&variable, k_caller_frame}, framed_expr{&atom, k_caller_frame}))
        .WillOnce(Invoke(unified))
        .WillOnce(Invoke(clashed));
    EXPECT_TRUE(evaluator.holds(&unification, k_caller_frame));
    EXPECT_FALSE(evaluator.holds(&unification, k_caller_frame));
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
    EXPECT_TRUE(evaluator.holds(&call, k_caller_frame));
    ON_CALL(bindings, whnf(framed_expr{&variable, k_first_frame})).WillByDefault(Return(bound_to));
    EXPECT_FALSE(evaluator.holds(&call, k_caller_frame));
}

// The guard binds and then fails, so its bindings are taken back before the next case. The body of the case that
// decides the call binds and holds, so its bindings are kept for the caller.
TEST_F(FunctionEvaluatorTest, WhatAFailedGuardBoundIsTakenBackAndWhatABodyThatHoldsBoundIsKept) {
    cases = {{.head = &first_head, .guard = {&unification, &is_variable}, .body = {}, .var_count = 1},
             {.head = &second_head, .guard = {}, .body = {&unification}, .var_count = 1}};
    match_head(&first_head, matched);
    match_head(&second_head, matched);
    EXPECT_CALL(frames, bump(1)).WillOnce(Return(k_first_frame)).WillOnce(Return(k_second_frame));
    ON_CALL(bindings, whnf(framed_expr{&variable, k_first_frame})).WillByDefault(Return(bound_to));
    ON_CALL(unifier, unify(_, _)).WillByDefault(Invoke(unified));
    EXPECT_CALL(layer_dropper, drop_layers(k_layer_count)).Times(1);
    EXPECT_TRUE(evaluator.holds(&call, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, AllHoldOnlyIfEachDoes) {
    EXPECT_TRUE(evaluator.holds_all({}, k_caller_frame));
    EXPECT_TRUE(evaluator.holds_all({&is_variable, &is_variable}, k_caller_frame));
    EXPECT_FALSE(evaluator.holds_all({&is_variable, &is_not_variable}, k_caller_frame));
}

TEST_F(FunctionEvaluatorTest, WhatConditionsBoundIsKeptIfTheyAllHoldAndTakenBackIfOneDoesNot) {
    ON_CALL(unifier, unify(_, _)).WillByDefault(Invoke(unified));
    EXPECT_CALL(layer_dropper, drop_layers(_)).Times(0);
    EXPECT_TRUE(evaluator.holds_all({&unification, &is_variable}, k_caller_frame));
    ::testing::Mock::VerifyAndClearExpectations(&layer_dropper);
    ON_CALL(bindings, whnf(framed_expr{&variable, k_caller_frame})).WillByDefault(Return(bound_to));
    EXPECT_CALL(layer_dropper, drop_layers(k_layer_count));
    EXPECT_FALSE(evaluator.holds_all({&unification, &is_variable}, k_caller_frame));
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
};

TEST_F(FunctionEvaluatorDecomposeTest, TheListIsUnifiedWithTheNameAndArgumentsInTheFunctorsFrame) {
    EXPECT_CALL(unifier, unify(framed_expr{&list, k_caller_frame}, framed_expr{&name_and_args, 7}))
        .WillOnce(Invoke(unified))
        .WillOnce(Invoke(clashed));
    EXPECT_TRUE(evaluator.holds(&decomposition, k_caller_frame));
    EXPECT_FALSE(evaluator.holds(&decomposition, k_caller_frame));
}

// The left side is an unbound variable of the search's frame 7. The list is [name, a | Tail] where Tail is bound to
// [b] of that frame, so the two arguments come from different frames.
struct FunctionEvaluatorComposeTest : public FunctionEvaluatorTest {
    FunctionEvaluatorComposeTest() {
        ON_CALL(bindings, whnf(framed_expr{&variable, k_caller_frame})).WillByDefault(Return(unbound));
        ON_CALL(bindings, whnf(framed_expr{&other_variable, k_caller_frame}))
            .WillByDefault(Return(framed_expr{&rest_b, 7}));
        ON_CALL(variables, make_var(0)).WillByDefault(Return(&first_arg_variable));
        ON_CALL(variables, make_var(1)).WillByDefault(Return(&second_arg_variable));
        ON_CALL(frames, bump(2)).WillByDefault(Return(k_first_frame));
        ON_CALL(exprs, make_functor(12, std::vector<const expr*>{&first_arg_variable, &second_arg_variable}))
            .WillByDefault(Return(&composed));
    }

    expr search_variable{expr::var{4}};
    framed_expr unbound{&search_variable, 7};
    expr first_arg_variable{expr::var{0}};
    expr second_arg_variable{expr::var{1}};
    expr composed{expr::functor{12, {&first_arg_variable, &second_arg_variable}}};
};

TEST_F(FunctionEvaluatorComposeTest, AnUnboundVariableIsUnifiedWithTheFunctorTheListNames) {
    const matched_t args{framed_expr{&argument_a, k_caller_frame}, framed_expr{&argument_b, 7}};
    InSequence in_order;
    EXPECT_CALL(binder, bind_pattern_variables(k_first_frame, Eq(args)));
    EXPECT_CALL(unifier, unify(unbound, framed_expr{&composed, k_first_frame})).WillOnce(Invoke(unified));
    EXPECT_TRUE(evaluator.holds(&composition, k_caller_frame));
}

TEST_F(FunctionEvaluatorComposeTest, AListThatDoesNotEndComposesNothing) {
    ON_CALL(bindings, whnf(framed_expr{&other_variable, k_caller_frame}))
        .WillByDefault(Return(framed_expr{&other_variable, 7}));
    EXPECT_CALL(unifier, unify(_, _)).Times(0);
    EXPECT_FALSE(evaluator.holds(&composition, k_caller_frame));
}

TEST_F(FunctionEvaluatorComposeTest, ANameThatIsAVariableOrHasArgumentsComposesNothing) {
    EXPECT_CALL(unifier, unify(_, _)).Times(0);
    EXPECT_FALSE(evaluator.holds(&decomposition, k_caller_frame)) << "its list starts with an unbound variable";
    EXPECT_FALSE(evaluator.holds(&composition_named_by_functor, k_caller_frame));
}

TEST_F(FunctionEvaluatorComposeTest, WhatIsNoListComposesNothing) {
    EXPECT_CALL(unifier, unify(_, _)).Times(0);
    EXPECT_FALSE(evaluator.holds(&composition_from_atom, k_caller_frame));
}
