#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/trailed_bind_map.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockBind {
    MOCK_METHOD(void, bind, (uint32_t, framed_expr));
};

struct MockUnbind {
    MOCK_METHOD(void, unbind, (uint32_t));
};

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr));
};

struct TrailedBindMapTest : public ::testing::Test {
    expr variable{expr::var{0}};
    expr atom{expr::functor{1, {}}};
    framed_expr value{&atom, 0};
    StrictMock<MockBind> binder;
    StrictMock<MockUnbind> unbinder;
    StrictMock<MockWhnf> reader;
    trailed_bind_map<StrictMock<MockBind>, StrictMock<MockUnbind>, StrictMock<MockWhnf>> trailed{binder, unbinder,
                                                                                               reader};
};

}

TEST_F(TrailedBindMapTest, ABindingIsPassedOnAndCounted) {
    EXPECT_EQ(trailed.count_bindings(), 0);
    EXPECT_CALL(binder, bind(7, value));
    trailed.bind(7, value);
    EXPECT_EQ(trailed.count_bindings(), 1);
}

TEST_F(TrailedBindMapTest, WhnfIsPassedOn) {
    EXPECT_CALL(reader, whnf(framed_expr{&variable, 3})).WillOnce(Return(value));
    EXPECT_EQ(trailed.whnf({&variable, 3}), value);
}

TEST_F(TrailedBindMapTest, TrimmingTakesBackTheLatestBindingsFirstDownToTheCountKept) {
    EXPECT_CALL(binder, bind(_, _)).Times(3);
    trailed.bind(7, value);
    trailed.bind(8, value);
    trailed.bind(9, value);
    InSequence in_order;
    EXPECT_CALL(unbinder, unbind(9));
    EXPECT_CALL(unbinder, unbind(8));
    trailed.trim_bindings(1);
    EXPECT_EQ(trailed.count_bindings(), 1);
}

TEST_F(TrailedBindMapTest, TrimmingToTheCurrentCountTakesNothingBack) {
    EXPECT_CALL(binder, bind(7, value));
    trailed.bind(7, value);
    trailed.trim_bindings(1);
    EXPECT_EQ(trailed.count_bindings(), 1);
}

TEST_F(TrailedBindMapTest, ClearingTakesEveryBindingBack) {
    EXPECT_CALL(binder, bind(_, _)).Times(2);
    trailed.bind(7, value);
    trailed.bind(8, value);
    InSequence in_order;
    EXPECT_CALL(unbinder, unbind(8));
    EXPECT_CALL(unbinder, unbind(7));
    trailed.clear_bindings();
    EXPECT_EQ(trailed.count_bindings(), 0);
}
