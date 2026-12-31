#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct MockFindBaseBinding {
    MOCK_METHOD(const framed_expr*, find, (uint32_t));
};

struct PnsOverlayBindMapTest : public ::testing::Test {
    PnsOverlayBindMapTest() {
        ON_CALL(globalizer, globalize(0, 0)).WillByDefault(Return(0));
        ON_CALL(globalizer, globalize(0, 1)).WillByDefault(Return(1));
        ON_CALL(globalizer, globalize(0, 2)).WillByDefault(Return(2));
        ON_CALL(base, find(_)).WillByDefault(Return(nullptr));
    }
    expr var0{expr::var{0}};
    expr var1{expr::var{1}};
    expr var2{expr::var{2}};
    expr atom{expr::functor{1, {}}};
    framed_expr base_var1{&var1, 0};
    NiceMock<MockGlobalize> globalizer;
    NiceMock<MockFindBaseBinding> base;
    pns_overlay_bind_map<NiceMock<MockGlobalize>, NiceMock<MockFindBaseBinding>> overlay{globalizer, base};
};

}

TEST_F(PnsOverlayBindMapTest, AVariableBoundNowhereIsItsOwnWhnf) {
    EXPECT_EQ(overlay.whnf({&var0, 0}).skeleton, &var0);
}

TEST_F(PnsOverlayBindMapTest, WhnfFollowsABaseBindingThenAScratchBinding) {
    ON_CALL(base, find(2)).WillByDefault(Return(&base_var1));
    overlay.bind(1, {&atom, 0});
    EXPECT_EQ(overlay.whnf({&var2, 0}).skeleton, &atom);
}

TEST_F(PnsOverlayBindMapTest, AScratchBindingIsFollowedWithoutAskingTheBase) {
    overlay.bind(1, {&atom, 0});
    EXPECT_CALL(base, find(1)).Times(0);
    EXPECT_EQ(overlay.whnf({&var1, 0}).skeleton, &atom);
}

TEST_F(PnsOverlayBindMapTest, ClearingForgetsScratchBindings) {
    overlay.bind(1, {&atom, 0});
    overlay.clear_bindings();
    EXPECT_EQ(overlay.whnf({&var1, 0}).skeleton, &var1);
}

TEST_F(PnsOverlayBindMapTest, BindingAScratchKeyTwiceBreaksTheInvariant) {
    overlay.bind(1, {&atom, 0});
    EXPECT_THROW(overlay.bind(1, {&atom, 0}), std::logic_error);
}

TEST_F(PnsOverlayBindMapTest, UnbindingForgetsOneScratchBindingAndKeepsTheOthers) {
    overlay.bind(1, {&atom, 0});
    overlay.bind(2, {&atom, 0});
    overlay.unbind(1);
    EXPECT_EQ(overlay.whnf({&var1, 0}).skeleton, &var1);
    EXPECT_EQ(overlay.whnf({&var2, 0}).skeleton, &atom);
    overlay.bind(1, {&var2, 0});
    EXPECT_EQ(overlay.whnf({&var1, 0}).skeleton, &atom);
}
