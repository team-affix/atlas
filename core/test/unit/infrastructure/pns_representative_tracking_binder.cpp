#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_representative_tracking_binder.hpp"
#include "value_objects/expr.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockBindSharedVar {
    MOCK_METHOD(void, bind, (uint32_t, framed_expr));
};

struct MockTrackBinding {
    MOCK_METHOD(void, track_binding, (uint32_t, framed_expr));
};

struct PnsRepresentativeTrackingBinderTest : public ::testing::Test {
    expr atom{expr::functor{1, {}}};
    StrictMock<MockBindSharedVar> shared;
    StrictMock<MockTrackBinding> representatives;
    pns_representative_tracking_binder<StrictMock<MockBindSharedVar>, StrictMock<MockTrackBinding>>
        binder{shared, representatives};
};

}

TEST_F(PnsRepresentativeTrackingBinderTest, TheBindingIsMadeThenTracked) {
    const framed_expr value{&atom, 2};
    InSequence order;
    EXPECT_CALL(shared, bind(6u, value));
    EXPECT_CALL(representatives, track_binding(6u, value));
    binder.bind(6, value);
}
