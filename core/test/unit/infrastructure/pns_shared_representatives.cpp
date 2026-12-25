#include <algorithm>
#include <stdexcept>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_shared_representatives.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

using key_list_t = std::vector<uint32_t>;

struct MockGetGoalExpr {
    MOCK_METHOD(framed_expr, get, (const goal_lineage*), (const));
};

struct MockCollectRepresentatives {
    MOCK_METHOD(key_list_t, collect_representatives, (framed_expr), (const));
};

// Each goal's expression and each bound value is a distinct placeholder; the mocked collector says which
// representatives it reaches.
struct PnsSharedRepresentativesTest : public ::testing::Test {
    expr g1_expr{expr::var{0}};
    expr g2_expr{expr::var{1}};
    expr g3_expr{expr::var{2}};
    expr value_expr{expr::var{3}};
    framed_expr value{&value_expr, 0};
    goal_lineage g1{.parent = nullptr, .idx = 1};
    goal_lineage g2{.parent = nullptr, .idx = 2};
    goal_lineage g3{.parent = nullptr, .idx = 3};
    NiceMock<MockGetGoalExpr> goals;
    NiceMock<MockCollectRepresentatives> collector;
    pns_shared_representatives<NiceMock<MockGetGoalExpr>, NiceMock<MockCollectRepresentatives>>
        index{goals, collector};

    void track(const goal_lineage* gl, const expr* goal_expr, key_list_t representatives) {
        ON_CALL(goals, get(gl)).WillByDefault(Return(framed_expr{goal_expr, 0}));
        ON_CALL(collector, collect_representatives(framed_expr{goal_expr, 0})).WillByDefault(Return(representatives));
        index.track_goal(gl);
    }

    void bind(uint32_t key, key_list_t value_representatives) {
        ON_CALL(collector, collect_representatives(value)).WillByDefault(Return(value_representatives));
        index.track_binding(key, value);
    }

    // The representatives a goal holds, sorted: the index keeps them in no particular order.
    key_list_t held(const goal_lineage* gl) const {
        const key_list_t* representatives = index.find_representatives(gl);
        if (representatives == nullptr)
            return key_list_t{};
        key_list_t sorted(representatives->begin(), representatives->end());
        std::sort(sorted.begin(), sorted.end());
        return sorted;
    }
};

}

TEST_F(PnsSharedRepresentativesTest, ATrackedGoalHoldsTheRepresentativesItsExpressionReaches) {
    track(&g1, &g1_expr, {10, 11});
    EXPECT_EQ(held(&g1), (key_list_t{10, 11}));
    EXPECT_EQ(index.count_goals_holding(10), 1u);
    EXPECT_EQ(index.count_goals_holding(11), 1u);
}

TEST_F(PnsSharedRepresentativesTest, EachRepresentativeCountsTheGoalsHoldingIt) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {10, 11});
    track(&g3, &g3_expr, {11});
    EXPECT_EQ(index.count_goals_holding(10), 2u);
    EXPECT_EQ(index.count_goals_holding(11), 2u);
}

TEST_F(PnsSharedRepresentativesTest, AGoalReachingNoRepresentativeHoldsNone) {
    track(&g1, &g1_expr, {});
    EXPECT_EQ(index.find_representatives(&g1), nullptr);
}

TEST_F(PnsSharedRepresentativesTest, ARepresentativeNoGoalHoldsCountsZero) {
    EXPECT_EQ(index.count_goals_holding(10), 0u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingMovesTheGoalsOfARepresentativeToTheRepresentativesOfItsValue) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {11});
    bind(10, {11});
    EXPECT_EQ(held(&g1), (key_list_t{11}));
    EXPECT_EQ(index.count_goals_holding(10), 0u);
    EXPECT_EQ(index.count_goals_holding(11), 2u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingThatJoinsTwoOfAGoalsRepresentativesLeavesTheGoalHoldingOne) {
    track(&g1, &g1_expr, {10, 11});
    bind(10, {11});
    EXPECT_EQ(held(&g1), (key_list_t{11}));
    EXPECT_EQ(index.count_goals_holding(11), 1u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingToAGroundTermLeavesItsGoalsHoldingNothingThroughIt) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {10});
    bind(10, {});
    EXPECT_EQ(index.find_representatives(&g1), nullptr);
    EXPECT_EQ(index.count_goals_holding(10), 0u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingOfARepresentativeNoGoalHoldsChangesNothing) {
    track(&g1, &g1_expr, {10});
    bind(12, {10});
    EXPECT_EQ(held(&g1), (key_list_t{10}));
    EXPECT_EQ(index.count_goals_holding(10), 1u);
}

TEST_F(PnsSharedRepresentativesTest, ABindingWhoseValueReachesTheBoundKeyBreaksTheInvariant) {
    track(&g1, &g1_expr, {10});
    EXPECT_THROW(bind(10, {10}), std::logic_error);
}

TEST_F(PnsSharedRepresentativesTest, AnUntrackedGoalNoLongerHoldsAnything) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {10});
    index.untrack_goal(&g2);
    EXPECT_EQ(index.find_representatives(&g2), nullptr);
    EXPECT_EQ(index.count_goals_holding(10), 1u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameUndoesABindingMadeSinceItWasPushed) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {11});
    index.push_frame();
    bind(10, {11});
    index.pop_frame();
    EXPECT_EQ(held(&g1), (key_list_t{10}));
    EXPECT_EQ(index.count_goals_holding(10), 1u);
    EXPECT_EQ(index.count_goals_holding(11), 1u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameForgetsTheGoalsTrackedSinceItWasPushed) {
    track(&g1, &g1_expr, {10});
    index.push_frame();
    track(&g2, &g2_expr, {10});
    index.pop_frame();
    EXPECT_EQ(index.find_representatives(&g2), nullptr);
    EXPECT_EQ(index.count_goals_holding(10), 1u);
}

TEST_F(PnsSharedRepresentativesTest, PoppingAFrameRestoresAGoalUntrackedSinceItWasPushed) {
    track(&g1, &g1_expr, {10});
    track(&g2, &g2_expr, {10});
    index.push_frame();
    index.untrack_goal(&g2);
    index.pop_frame();
    EXPECT_EQ(held(&g2), (key_list_t{10}));
    EXPECT_EQ(index.count_goals_holding(10), 2u);
}
