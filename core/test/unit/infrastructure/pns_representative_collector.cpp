#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_representative_collector.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;

namespace {

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr), (const));
};

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

using key_list_t = std::vector<uint32_t>;

// Variables in frame 0 have global key index + 10; in frame 5, index + 50.
struct PnsRepresentativeCollectorTest : public ::testing::Test {
    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr z{expr::var{2}};
    expr atom{expr::functor{9, {}}};
    expr g_z{expr::functor{8, {&z}}};
    expr f_y_g_z{expr::functor{7, {&y, &g_z}}};
    expr p_x{expr::functor{1, {&x}}};
    expr p_x_x{expr::functor{1, {&x, &x}}};
    expr p_x_y{expr::functor{1, {&x, &y}}};
    expr p_z_x{expr::functor{1, {&z, &x}}};
    expr p_atom{expr::functor{1, {&atom}}};
    NiceMock<MockWhnf> whnf;
    NiceMock<MockGlobalize> globalize;
    pns_representative_collector<NiceMock<MockWhnf>, NiceMock<MockGlobalize>> collector{whnf, globalize};

    PnsRepresentativeCollectorTest() {
        ON_CALL(whnf, whnf(_)).WillByDefault(ReturnArg<0>());
        for (uint32_t index = 0; index < 3; ++index) {
            ON_CALL(globalize, globalize(0, index)).WillByDefault(Return(index + 10));
            ON_CALL(globalize, globalize(5, index)).WillByDefault(Return(index + 50));
        }
    }
};

}

TEST_F(PnsRepresentativeCollectorTest, AnUnboundVariableIsItsOwnRepresentative) {
    EXPECT_EQ(collector.collect_representatives(framed_expr{&x, 0}), (key_list_t{10}));
}

TEST_F(PnsRepresentativeCollectorTest, AFunctorsArgumentsAreCollectedInItsFrame) {
    EXPECT_EQ(collector.collect_representatives(framed_expr{&p_x_y, 5}), (key_list_t{50, 51}));
}

TEST_F(PnsRepresentativeCollectorTest, AVariableBoundToAFunctorReachesTheVariablesInsideItAtAnyDepth) {
    ON_CALL(whnf, whnf(framed_expr{&x, 0})).WillByDefault(Return(framed_expr{&f_y_g_z, 0}));
    EXPECT_EQ(collector.collect_representatives(framed_expr{&p_x, 0}), (key_list_t{11, 12}));
}

TEST_F(PnsRepresentativeCollectorTest, AVariableBoundToAVariableReachesThatVariable) {
    ON_CALL(whnf, whnf(framed_expr{&x, 0})).WillByDefault(Return(framed_expr{&y, 5}));
    EXPECT_EQ(collector.collect_representatives(framed_expr{&p_x, 0}), (key_list_t{51}));
}

TEST_F(PnsRepresentativeCollectorTest, AVariableReachedTwiceIsCollectedOnce) {
    EXPECT_EQ(collector.collect_representatives(framed_expr{&p_x_x, 0}), (key_list_t{10}));
}

TEST_F(PnsRepresentativeCollectorTest, RepresentativesComeSortedWhateverOrderTheExpressionReachesThem) {
    EXPECT_EQ(collector.collect_representatives(framed_expr{&p_z_x, 0}), (key_list_t{10, 12}));
}

TEST_F(PnsRepresentativeCollectorTest, AGroundExpressionHasNoRepresentatives) {
    EXPECT_TRUE(collector.collect_representatives(framed_expr{&p_atom, 0}).empty());
}
