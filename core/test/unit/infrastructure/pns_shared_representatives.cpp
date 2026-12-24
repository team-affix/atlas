#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_shared_representatives.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnArg;

namespace {

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockWhnf {
    MOCK_METHOD(framed_expr, whnf, (framed_expr), (const));
};

struct MockGlobalize {
    MOCK_METHOD(uint32_t, globalize, (uint32_t, uint32_t), (const));
};

// Variables live in frame 0, and each one's global key is its index plus 10.
struct PnsSharedRepresentativesTest : public ::testing::Test {
    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr z{expr::var{2}};
    expr w{expr::var{3}};
    expr atom{expr::functor{9, {}}};
    expr g_w{expr::functor{8, {&w}}};
    expr f_z_g_w{expr::functor{7, {&z, &g_w}}};
    expr p_x{expr::functor{1, {&x}}};
    expr p_x_x{expr::functor{1, {&x, &x}}};
    expr p_x_y{expr::functor{1, {&x, &y}}};
    expr q_x{expr::functor{2, {&x}}};
    expr q_y{expr::functor{2, {&y}}};
    expr q_w{expr::functor{2, {&w}}};
    expr q_x_y{expr::functor{2, {&x, &y}}};
    expr r_y{expr::functor{3, {&y}}};
    expr p_atom{expr::functor{1, {&atom}}};
    goal_lineage g1{.parent = nullptr, .idx = 1};
    goal_lineage g2{.parent = nullptr, .idx = 2};
    goal_lineage g3{.parent = nullptr, .idx = 3};
    NiceMock<MockGetGoalExpr> goals;
    NiceMock<MockWhnf> whnf;
    NiceMock<MockGlobalize> globalize;
    pns_shared_representatives<NiceMock<MockGetGoalExpr>, NiceMock<MockWhnf>, NiceMock<MockGlobalize>>
        representatives{goals, whnf, globalize};

    PnsSharedRepresentativesTest() {
        ON_CALL(whnf, whnf(_)).WillByDefault(ReturnArg<0>());
        for (uint32_t index = 0; index < 4; ++index)
            ON_CALL(globalize, globalize(0, index)).WillByDefault(Return(index + 10));
    }

    void track(const goal_lineage* gl, const expr* goal) {
        ON_CALL(goals, get(gl)).WillByDefault(Return(framed_expr{goal, 0}));
        representatives.track_goal(gl);
    }

    void bind(const expr* var, const expr* value) {
        ON_CALL(whnf, whnf(framed_expr{var, 0})).WillByDefault(Return(framed_expr{value, 0}));
    }
};

}

TEST_F(PnsSharedRepresentativesTest, EachGoalCountsTheOtherGoalsThatReachItsRepresentatives) {
    track(&g1, &p_x);
    track(&g2, &q_x_y);
    track(&g3, &r_y);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 2u);
    EXPECT_EQ(representatives.find_shared_degree(&g3), 1u);
}

TEST_F(PnsSharedRepresentativesTest, AVariableBoundToAFunctorReachesTheRepresentativesInsideItAtAnyDepth) {
    bind(&x, &f_z_g_w);
    track(&g1, &p_x);
    track(&g2, &q_w);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 1u);
}

TEST_F(PnsSharedRepresentativesTest, AGoalReachingARepresentativeTwiceHoldsItOnce) {
    track(&g1, &p_x_x);
    track(&g2, &q_x);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 1u);
}

TEST_F(PnsSharedRepresentativesTest, AGroundGoalSharesNothing) {
    track(&g1, &p_atom);
    track(&g2, &q_x);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 0u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingMovesTheGoalsOfARepresentativeToTheRepresentativesOfItsValue) {
    track(&g1, &p_x);
    track(&g2, &q_y);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
    representatives.track_binding(10, framed_expr{&y, 0});
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 1u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingThatJoinsTwoOfAGoalsRepresentativesCountsTheGoalOnce) {
    track(&g1, &p_x_y);
    track(&g2, &q_x);
    representatives.track_binding(10, framed_expr{&y, 0});
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 1u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingToAGroundTermLeavesTheGoalsSharingNothingThroughIt) {
    track(&g1, &p_x);
    track(&g2, &q_x);
    representatives.track_binding(10, framed_expr{&atom, 0});
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 0u);
}

TEST_F(PnsSharedRepresentativesTest, AnUntrackedGoalNoLongerCountsForTheOthers) {
    track(&g1, &p_x);
    track(&g2, &q_x);
    representatives.untrack_goal(&g2);
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 0u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameUndoesABindingMadeSinceItWasPushed) {
    track(&g1, &p_x);
    track(&g2, &q_y);
    track(&g3, &r_y);
    representatives.push_frame();
    representatives.track_binding(10, framed_expr{&y, 0});
    EXPECT_EQ(representatives.find_shared_degree(&g1), 2u);
    representatives.pop_frame();
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
    EXPECT_EQ(representatives.find_shared_degree(&g2), 1u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameForgetsTheGoalsTrackedSinceItWasPushed) {
    track(&g1, &p_x);
    representatives.push_frame();
    track(&g2, &q_x);
    representatives.pop_frame();
    EXPECT_EQ(representatives.find_shared_degree(&g1), 0u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameRestoresAGoalUntrackedSinceItWasPushed) {
    track(&g1, &p_x);
    track(&g2, &q_x);
    representatives.push_frame();
    representatives.untrack_goal(&g2);
    representatives.pop_frame();
    EXPECT_EQ(representatives.find_shared_degree(&g1), 1u);
}
