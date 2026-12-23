#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_bind_map.hpp"
#include "functor_fixture.hpp"
#include "value_objects/expr.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct PnsBindMapTest : public ::testing::Test {
    PnsBindMapTest() {
        ON_CALL(globalizer, globalize(0, 0)).WillByDefault(Return(0));
        ON_CALL(globalizer, globalize(0, 1)).WillByDefault(Return(1));
        ON_CALL(globalizer, globalize(0, 2)).WillByDefault(Return(2));
    }
    test_functors functors;
    NiceMock<MockGlobalize> globalizer;
    pns_bind_map<NiceMock<MockGlobalize>> map{globalizer};
    expr var0{expr::var{0}};
    expr var1{expr::var{1}};
    expr var2{expr::var{2}};
    expr atom{expr::functor{functors.id("a"), {}}};
};

}

TEST_F(PnsBindMapTest, AnUnboundVariableIsItsOwnWhnf) {
    EXPECT_EQ(map.whnf({&var0, 0}).skeleton, &var0);
    EXPECT_EQ(map.find(0), nullptr);
}

TEST_F(PnsBindMapTest, WhnfFollowsAChainToItsEnd) {
    map.bind(2, {&var1, 0});
    map.bind(1, {&atom, 0});
    EXPECT_EQ(map.whnf({&var2, 0}).skeleton, &atom);
}

TEST_F(PnsBindMapTest, WhnfLeavesEveryLinkOfAChainInPlace) {
    map.bind(2, {&var1, 0});
    map.bind(1, {&atom, 0});
    (void)map.whnf({&var2, 0});
    ASSERT_NE(map.find(2), nullptr);
    EXPECT_EQ(map.find(2)->skeleton, &var1);
    ASSERT_NE(map.find(1), nullptr);
    EXPECT_EQ(map.find(1)->skeleton, &atom);
}

TEST_F(PnsBindMapTest, PoppingAFrameRemovesTheBindingsMadeSinceItWasPushed) {
    map.bind(2, {&var1, 0});
    map.push_frame();
    map.bind(1, {&atom, 0});
    map.pop_frame();
    EXPECT_EQ(map.find(1), nullptr);
    EXPECT_EQ(map.whnf({&var2, 0}).skeleton, &var1);
}

TEST_F(PnsBindMapTest, BindingAKeyTwiceBreaksTheInvariant) {
    map.bind(1, {&atom, 0});
    EXPECT_THROW(map.bind(1, {&atom, 0}), std::logic_error);
}

TEST_F(PnsBindMapTest, BindingAVariableToAYoungerOneBreaksTheInvariant) {
    EXPECT_THROW(map.bind(1, {&var2, 0}), std::logic_error);
}

TEST_F(PnsBindMapTest, PoppingTheBaseFrameBreaksTheInvariant) {
    EXPECT_THROW(map.pop_frame(), std::logic_error);
}
