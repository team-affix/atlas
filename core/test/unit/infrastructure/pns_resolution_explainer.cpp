#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/pns_resolution_explainer.hpp"
#include "value_objects/expr.hpp"

using ::testing::ByMove;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockFindUnification {
    MOCK_METHOD(const pns_resolution_unification&, find_unification, (const pns_path*), (const));
};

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

coroutine<uint32_t, bool> successful_unification_binding_one_var() {
    co_yield 9u;
    co_return true;
}

coroutine<uint32_t, bool> failed_unification() {
    co_return false;
}

struct PnsResolutionExplainerTest : public ::testing::Test {
    PnsResolutionExplainerTest() {
        ON_CALL(unifications, find_unification(&node)).WillByDefault(ReturnRef(unification));
        ON_CALL(get_reads, get_reads()).WillByDefault(ReturnRef(reads));
    }
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_path parent{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path node{.parent = &parent, .resolution = nullptr, .depth = 2};
    pns_resolution_unification unification{.goal = {&goal_expr, 0}, .head = {&head_expr, 6}};
    std::vector<uint32_t> reads{3, 5};
    NiceMock<MockFindUnification> unifications;
    StrictMock<MockSetHorizon> horizon;
    StrictMock<MockClearScratchBindings> scratch;
    StrictMock<MockClearReads> recorder;
    StrictMock<MockUnify> unifier;
    NiceMock<MockGetReads> get_reads;
    pns_resolution_explainer<NiceMock<MockFindUnification>, StrictMock<MockSetHorizon>,
                             StrictMock<MockClearScratchBindings>, StrictMock<MockClearReads>, StrictMock<MockUnify>,
                             NiceMock<MockGetReads>>
        explainer{unifications, horizon, scratch, recorder, unifier, get_reads};
};

}

TEST_F(PnsResolutionExplainerTest, TheResolutionIsUnifiedAfreshBeforeItsNodeAndTheSharedBindingsItReadAreReturned) {
    {
        InSequence order;
        EXPECT_CALL(horizon, set_horizon(&parent));
        EXPECT_CALL(scratch, clear_bindings());
        EXPECT_CALL(recorder, clear_reads());
        EXPECT_CALL(unifier, unify(unification.goal, unification.head))
            .WillOnce(Return(ByMove(successful_unification_binding_one_var())));
    }
    EXPECT_EQ(explainer.explain_resolution(&node), reads);
}

TEST_F(PnsResolutionExplainerTest, AResolutionThatNoLongerUnifiesBreaksTheInvariant) {
    EXPECT_CALL(horizon, set_horizon(&parent));
    EXPECT_CALL(scratch, clear_bindings());
    EXPECT_CALL(recorder, clear_reads());
    EXPECT_CALL(unifier, unify(unification.goal, unification.head)).WillOnce(Return(ByMove(failed_unification())));
    EXPECT_THROW(explainer.explain_resolution(&node), std::logic_error);
}
