#include <string>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/term_pattern_matcher.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;
using ::testing::ReturnRef;

namespace {

struct MockSolverView {
    const void* maker = nullptr;
    MOCK_METHOD(framed_expr, whnf, (const void*, framed_expr), (const));
    MOCK_METHOD(const std::string&, get_functor_name, (const void*, uint32_t), (const));
};

struct TermPatternMatcherTest : public ::testing::Test {
    TermPatternMatcherTest() {
        ON_CALL(view, whnf(view.maker, _)).WillByDefault(ReturnArg<1>());
        ON_CALL(view, get_functor_name(view.maker, 2)).WillByDefault(ReturnRef(zero_name));
        ON_CALL(view, get_functor_name(view.maker, 3)).WillByDefault(ReturnRef(suc_name));
    }

    std::string zero_name = "zero";
    std::string suc_name = "suc";
    expr zero{expr::functor{2, {}}};
    expr x{expr::var{0}};
    expr suc_zero{expr::functor{3, {&zero}}};
    expr suc_x{expr::functor{3, {&x}}};
    term_pattern any{.functor_name = std::nullopt, .args = {}};
    term_pattern zero_pattern{.functor_name = "zero", .args = {}};
    term_pattern suc_any{.functor_name = "suc", .args = {any}};
    term_pattern suc_of_zero{.functor_name = "suc", .args = {zero_pattern}};
    NiceMock<MockSolverView> view;
    term_pattern_matcher<NiceMock<MockSolverView>> matcher;
};

}

TEST_F(TermPatternMatcherTest, AnyTermMatchesWithoutBeingLookedAt) {
    EXPECT_CALL(view, whnf(_, _)).Times(0);
    EXPECT_TRUE(matcher.matches(view, {&x, 4}, any));
}

TEST_F(TermPatternMatcherTest, AnUnboundVariableHasNoFunctorYet) {
    EXPECT_FALSE(matcher.matches(view, {&x, 4}, zero_pattern));
}

TEST_F(TermPatternMatcherTest, ABoundVariableMatchesAsWhatItIsBoundTo) {
    EXPECT_CALL(view, whnf(view.maker, framed_expr{&x, 4})).WillOnce(Return(framed_expr{&zero, 0}));
    EXPECT_TRUE(matcher.matches(view, {&x, 4}, zero_pattern));
}

TEST_F(TermPatternMatcherTest, AnotherFunctorDoesNotMatch) {
    EXPECT_FALSE(matcher.matches(view, {&suc_zero, 4}, term_pattern{.functor_name = "zero", .args = {any}}));
}

TEST_F(TermPatternMatcherTest, AnotherNumberOfArgumentsDoesNotMatch) {
    EXPECT_FALSE(matcher.matches(view, {&suc_zero, 4}, term_pattern{.functor_name = "suc", .args = {}}));
}

TEST_F(TermPatternMatcherTest, ArgumentsMustMatchToo) {
    EXPECT_TRUE(matcher.matches(view, {&suc_zero, 4}, suc_of_zero));
    EXPECT_TRUE(matcher.matches(view, {&suc_x, 4}, suc_any));
    EXPECT_FALSE(matcher.matches(view, {&suc_x, 4}, suc_of_zero));
}

TEST_F(TermPatternMatcherTest, ArgumentsAreReadInTheFrameOfTheTermTheyAreIn) {
    EXPECT_CALL(view, whnf(view.maker, framed_expr{&x, 4})).WillOnce(Return(framed_expr{&suc_x, 9}));
    EXPECT_CALL(view, whnf(view.maker, framed_expr{&x, 9})).WillOnce(Return(framed_expr{&zero, 0}));
    EXPECT_TRUE(matcher.matches(view, {&x, 4}, suc_of_zero));
}
