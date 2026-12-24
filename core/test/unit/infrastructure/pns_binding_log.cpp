#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_binding_log.hpp"
#include "functor_fixture.hpp"
#include "value_objects/expr.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct PnsBindingLogTest : public ::testing::Test {
    PnsBindingLogTest() {
        ON_CALL(globalizer, globalize(0, 0)).WillByDefault(Return(0));
        ON_CALL(globalizer, globalize(0, 1)).WillByDefault(Return(1));
        ON_CALL(globalizer, globalize(0, 2)).WillByDefault(Return(2));
    }
    test_functors functors;
    NiceMock<MockGlobalize> globalizer;
    pns_binding_log<NiceMock<MockGlobalize>> log{globalizer};
    expr var0{expr::var{0}};
    expr var1{expr::var{1}};
    expr var2{expr::var{2}};
    expr atom{expr::functor{functors.id("a"), {}}};
};

}

TEST_F(PnsBindingLogTest, AnUnboundVariableHasNoBinding) {
    EXPECT_EQ(log.find(0), nullptr);
}

TEST_F(PnsBindingLogTest, EveryLinkOfAChainIsFoundAsItWasMade) {
    log.record_binding(2, {&var1, 0});
    log.record_binding(1, {&atom, 0});
    ASSERT_NE(log.find(2), nullptr);
    EXPECT_EQ(log.find(2)->skeleton, &var1);
    ASSERT_NE(log.find(1), nullptr);
    EXPECT_EQ(log.find(1)->skeleton, &atom);
}

TEST_F(PnsBindingLogTest, PoppingAFrameRemovesTheBindingsMadeSinceItWasPushed) {
    log.record_binding(2, {&var1, 0});
    log.push_frame();
    log.record_binding(1, {&atom, 0});
    log.pop_frame();
    EXPECT_EQ(log.find(1), nullptr);
    ASSERT_NE(log.find(2), nullptr);
    EXPECT_EQ(log.find(2)->skeleton, &var1);
}

TEST_F(PnsBindingLogTest, RecordingAKeyTwiceBreaksTheInvariant) {
    log.record_binding(1, {&atom, 0});
    EXPECT_THROW(log.record_binding(1, {&atom, 0}), std::logic_error);
}

TEST_F(PnsBindingLogTest, BindingAVariableToAYoungerOneBreaksTheInvariant) {
    EXPECT_THROW(log.record_binding(1, {&var2, 0}), std::logic_error);
}

TEST_F(PnsBindingLogTest, PoppingTheBaseFrameBreaksTheInvariant) {
    EXPECT_THROW(log.pop_frame(), std::logic_error);
}
