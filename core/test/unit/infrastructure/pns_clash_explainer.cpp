#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/pns_clash_explainer.hpp"
#include "value_objects/expr.hpp"

using ::testing::ByMove;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockSetHorizon {
    MOCK_METHOD(void, set_horizon, (const pns_path*));
};

struct MockClearScratchBindings {
    MOCK_METHOD(void, clear_bindings, ());
};

struct MockClearReads {
    MOCK_METHOD(void, clear_reads, ());
};

struct MockUnify {
    MOCK_METHOD((coroutine<uint32_t, bool>), unify, (framed_expr, framed_expr));
};

struct MockGetReads {
    MOCK_METHOD(const std::vector<uint32_t>&, get_reads, (), (const));
};

coroutine<uint32_t, bool> failed_unification_binding_one_var() {
    co_yield 9u;
    co_return false;
}

coroutine<uint32_t, bool> successful_unification() {
    co_return true;
}

struct PnsClashExplainerTest : public ::testing::Test {
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_clash clash{.unification = {.goal = {&goal_expr, 0}, .head = {&head_expr, 6}}, .node = &node};
    std::vector<uint32_t> reads{3, 5};
    StrictMock<MockSetHorizon> horizon;
    StrictMock<MockClearScratchBindings> scratch;
    StrictMock<MockClearReads> recorder;
    StrictMock<MockUnify> unifier;
    NiceMock<MockGetReads> get_reads;
    pns_clash_explainer<StrictMock<MockSetHorizon>, StrictMock<MockClearScratchBindings>, StrictMock<MockClearReads>,
                        StrictMock<MockUnify>, NiceMock<MockGetReads>>
        explainer{horizon, scratch, recorder, unifier, get_reads};
};

}

TEST_F(PnsClashExplainerTest, TheClashIsUnifiedAfreshUpToItsNodeAndTheSharedBindingsItReadAreReturned) {
    ON_CALL(get_reads, get_reads()).WillByDefault(ReturnRef(reads));
    {
        InSequence order;
        EXPECT_CALL(horizon, set_horizon(&node));
        EXPECT_CALL(scratch, clear_bindings());
        EXPECT_CALL(recorder, clear_reads());
        EXPECT_CALL(unifier, unify(clash.unification.goal, clash.unification.head))
            .WillOnce(Return(ByMove(failed_unification_binding_one_var())));
    }
    EXPECT_EQ(explainer.explain(clash), reads);
}

TEST_F(PnsClashExplainerTest, AClashThatUnifiesBreaksTheInvariant) {
    ON_CALL(get_reads, get_reads()).WillByDefault(ReturnRef(reads));
    EXPECT_CALL(horizon, set_horizon(&node));
    EXPECT_CALL(scratch, clear_bindings());
    EXPECT_CALL(recorder, clear_reads());
    EXPECT_CALL(unifier, unify(clash.unification.goal, clash.unification.head)).WillOnce(Return(ByMove(successful_unification())));
    EXPECT_THROW(explainer.explain(clash), std::logic_error);
}
