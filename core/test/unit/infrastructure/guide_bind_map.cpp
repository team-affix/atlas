// guide_bind_map: bindings in layers over a read-only base. What was bound since a layer was opened goes when the
// layers are dropped down to where they were, and stays if they are not.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_bind_map.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

struct MockFindBaseBinding {
    MOCK_METHOD(const framed_expr*, find, (uint32_t), (const));
};

struct GuideBindMapTest : public ::testing::Test {
    GuideBindMapTest() {
        ON_CALL(globalizer, globalize(0, 0)).WillByDefault(Return(0));
        ON_CALL(globalizer, globalize(0, 1)).WillByDefault(Return(1));
        ON_CALL(globalizer, globalize(0, 2)).WillByDefault(Return(2));
        ON_CALL(base, find(_)).WillByDefault(Return(nullptr));
    }

    expr var0{expr::var{0}};
    expr var1{expr::var{1}};
    expr var2{expr::var{2}};
    expr atom_a{expr::functor{10, {}}};
    expr atom_b{expr::functor{11, {}}};
    framed_expr unbound0{&var0, 0};
    framed_expr unbound1{&var1, 0};
    framed_expr unbound2{&var2, 0};
    framed_expr value_a{&atom_a, 0};
    framed_expr value_b{&atom_b, 0};
    NiceMock<MockGlobalize> globalizer;
    NiceMock<MockFindBaseBinding> base;
    guide_bind_map<NiceMock<MockGlobalize>, NiceMock<MockFindBaseBinding>> bindings{globalizer, base};
};

}

TEST_F(GuideBindMapTest, AnUnboundVariableStandsForItself) {
    EXPECT_EQ(bindings.whnf(unbound0), unbound0);
    EXPECT_EQ(bindings.whnf(value_a), value_a);
}

TEST_F(GuideBindMapTest, ABindingIsFollowedAndSoIsAChainOfThem) {
    bindings.bind(0, unbound1);
    bindings.bind(1, value_a);
    EXPECT_EQ(bindings.whnf(unbound0), value_a);
}

TEST_F(GuideBindMapTest, ABindingOfTheBaseIsFollowedAndTheBaseIsOnlyAsked) {
    ON_CALL(base, find(1)).WillByDefault(Return(&value_b));
    bindings.bind(0, unbound1);
    EXPECT_EQ(bindings.whnf(unbound0), value_b);
}

TEST_F(GuideBindMapTest, ABindingOfALayerHidesTheBasesForTheSameVariable) {
    ON_CALL(base, find(0)).WillByDefault(Return(&value_b));
    bindings.bind(0, value_a);
    EXPECT_EQ(bindings.whnf(unbound0), value_a);
}

TEST_F(GuideBindMapTest, OpeningALayerGivesTheNumberOfLayersThereWereBefore) {
    EXPECT_EQ(bindings.open_layer(), 1);
    EXPECT_EQ(bindings.open_layer(), 2);
    EXPECT_EQ(bindings.open_layer(), 3);
}

TEST_F(GuideBindMapTest, DroppingALayerTakesBackWhatWasBoundSinceItWasOpenedAndKeepsTheRest) {
    bindings.bind(0, value_a);
    const size_t layer_count_before = bindings.open_layer();
    bindings.bind(1, value_b);
    bindings.drop_layers(layer_count_before);
    EXPECT_EQ(bindings.whnf(unbound0), value_a);
    EXPECT_EQ(bindings.whnf(unbound1), unbound1);
    EXPECT_EQ(bindings.open_layer(), layer_count_before);
}

// The inner layer was opened by something that held, so it was left open. Dropping down to the outer one's count
// takes both.
TEST_F(GuideBindMapTest, DroppingDownToALayerTakesTheLayersLeftOpenAboveIt) {
    const size_t outer_count_before = bindings.open_layer();
    bindings.bind(0, value_a);
    bindings.open_layer();
    bindings.bind(1, value_b);
    bindings.open_layer();
    bindings.bind(2, value_a);
    bindings.drop_layers(outer_count_before);
    EXPECT_EQ(bindings.whnf(unbound0), unbound0);
    EXPECT_EQ(bindings.whnf(unbound1), unbound1);
    EXPECT_EQ(bindings.whnf(unbound2), unbound2);
    EXPECT_EQ(bindings.open_layer(), outer_count_before);
}

TEST_F(GuideBindMapTest, ALayerThatIsNotDroppedKeepsItsBindingsUnderTheNextOne) {
    bindings.open_layer();
    bindings.bind(0, value_a);
    const size_t layer_count_before = bindings.open_layer();
    bindings.bind(1, value_b);
    bindings.drop_layers(layer_count_before);
    EXPECT_EQ(bindings.whnf(unbound0), value_a);
}

TEST_F(GuideBindMapTest, AVariableWhoseBindingWasDroppedCanBeBoundAgain) {
    const size_t layer_count_before = bindings.open_layer();
    bindings.bind(0, value_a);
    bindings.drop_layers(layer_count_before);
    bindings.bind(0, value_b);
    EXPECT_EQ(bindings.whnf(unbound0), value_b);
}

TEST_F(GuideBindMapTest, DroppingDownToTheLayersThereAreChangesNothing) {
    bindings.bind(0, value_a);
    bindings.drop_layers(1);
    EXPECT_EQ(bindings.whnf(unbound0), value_a);
}

TEST_F(GuideBindMapTest, ClearingTakesEveryBindingAndEveryLayerThatWasOpened) {
    bindings.bind(0, value_a);
    bindings.open_layer();
    bindings.bind(1, value_b);
    bindings.clear_bindings();
    EXPECT_EQ(bindings.whnf(unbound0), unbound0);
    EXPECT_EQ(bindings.whnf(unbound1), unbound1);
    EXPECT_EQ(bindings.open_layer(), 1);
}
