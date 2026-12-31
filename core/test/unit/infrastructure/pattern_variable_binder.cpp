#include <optional>
#include <stdexcept>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pattern_variable_binder.hpp"

using ::testing::_;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct MockBind {
    MOCK_METHOD(void, bind, (uint32_t, framed_expr));
};

struct PatternVariableBinderTest : public ::testing::Test {
    static constexpr uint32_t k_frame = k_first_guide_frame_offset + 40;

    expr shape{expr::functor{5, {}}};
    framed_expr matched_a{&shape, 10};
    framed_expr matched_b{&shape, 20};
    StrictMock<MockGlobalize> globalizer;
    StrictMock<MockBind> bindings;
    pattern_variable_binder<StrictMock<MockGlobalize>, StrictMock<MockBind>> binder{globalizer, bindings};
};

}

TEST_F(PatternVariableBinderTest, EachMatchedVariableIsBoundInTheFrameToWhatItMatched) {
    EXPECT_CALL(globalizer, globalize(k_frame, 0)).WillOnce(Return(700));
    EXPECT_CALL(globalizer, globalize(k_frame, 1)).WillOnce(Return(701));
    EXPECT_CALL(bindings, bind(700, matched_a));
    EXPECT_CALL(bindings, bind(701, matched_b));
    binder.bind_pattern_variables(k_frame, {matched_a, matched_b});
}

TEST_F(PatternVariableBinderTest, AVariableThatMatchedNothingIsLeftUnbound) {
    EXPECT_CALL(globalizer, globalize(k_frame, 1)).WillOnce(Return(701));
    EXPECT_CALL(bindings, bind(701, matched_b));
    binder.bind_pattern_variables(k_frame, {std::nullopt, matched_b, std::nullopt});
}

TEST_F(PatternVariableBinderTest, NothingMatchedBindsNothing) {
    binder.bind_pattern_variables(k_frame, {});
}

TEST_F(PatternVariableBinderTest, AFrameOfTheSearchIsRefused) {
    EXPECT_THROW(binder.bind_pattern_variables(k_first_guide_frame_offset - 1, {matched_a}), std::logic_error);
}
