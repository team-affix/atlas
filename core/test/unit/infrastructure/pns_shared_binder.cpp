#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_shared_binder.hpp"
#include "functor_fixture.hpp"
#include "value_objects/expr.hpp"

using ::testing::StrictMock;

namespace {

struct MockRecordBinding {
    MOCK_METHOD(void, record_binding, (uint32_t, framed_expr));
};

struct MockBindVar {
    MOCK_METHOD(void, bind, (uint32_t, framed_expr));
};

struct PnsSharedBinderTest : public ::testing::Test {
    test_functors functors;
    expr atom{expr::functor{functors.id("a"), {}}};
    StrictMock<MockRecordBinding> log;
    StrictMock<MockBindVar> lookup;
    pns_shared_binder<StrictMock<MockRecordBinding>, StrictMock<MockBindVar>> binder{log, lookup};
};

}

TEST_F(PnsSharedBinderTest, ABindingIsRecordedAndBoundForLookup) {
    const framed_expr value{&atom, 3};
    EXPECT_CALL(log, record_binding(7, value));
    EXPECT_CALL(lookup, bind(7, value));
    binder.bind(7, value);
}
