#include <stdexcept>
#include <set>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_constrained_goal_chooser.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockListActiveGoals {
    MOCK_METHOD(const std::set<const goal_lineage*>&, list_active_goals, (), (const));
};

struct MockFindSurvivorFraction {
    MOCK_METHOD(double, find_survivor_fraction, (const goal_lineage*), (const));
};

struct MockFindSharedDegree {
    MOCK_METHOD(size_t, find_shared_degree, (const goal_lineage*), (const));
};

using goal_set_t = std::set<const goal_lineage*>;

struct PnsConstrainedGoalChooserTest : public ::testing::Test {
    goal_lineage goal_a{.parent = nullptr, .idx = 0};
    goal_lineage goal_b{.parent = nullptr, .idx = 1};
    goal_set_t listed{&goal_a, &goal_b};
    goal_set_t none{};
    NiceMock<MockListActiveGoals> goals;
    NiceMock<MockFindSurvivorFraction> fractions;
    NiceMock<MockFindSharedDegree> degrees;
    pns_constrained_goal_chooser<NiceMock<MockListActiveGoals>, NiceMock<MockFindSurvivorFraction>,
                                 NiceMock<MockFindSharedDegree>>
        chooser{goals, fractions, degrees};

    PnsConstrainedGoalChooserTest() {
        ON_CALL(goals, list_active_goals()).WillByDefault(ReturnRef(listed));
    }

    void stat(const goal_lineage* gl, double fraction, size_t degree) {
        ON_CALL(fractions, find_survivor_fraction(gl)).WillByDefault(Return(fraction));
        ON_CALL(degrees, find_shared_degree(gl)).WillByDefault(Return(degree));
    }
};

}

TEST_F(PnsConstrainedGoalChooserTest, TheGoalWithFewerSurvivingCandidatesIsChosen) {
    stat(&goal_a, 0.5, 0);
    stat(&goal_b, 0.25, 0);
    EXPECT_EQ(chooser.choose_goal(), &goal_b);
}

TEST_F(PnsConstrainedGoalChooserTest, SharingMoreRepresentativesMakesAGoalMoreConstrained) {
    stat(&goal_a, 0.5, 1);
    stat(&goal_b, 0.5, 0);
    EXPECT_EQ(chooser.choose_goal(), &goal_a);
}

TEST_F(PnsConstrainedGoalChooserTest, TheFractionIsDividedByOnePlusTheDegree) {
    stat(&goal_a, 0.3, 0);
    stat(&goal_b, 1.0, 3);
    EXPECT_EQ(chooser.choose_goal(), &goal_b);
}

TEST_F(PnsConstrainedGoalChooserTest, ATieGoesToTheGoalListedFirst) {
    stat(&goal_a, 0.5, 1);
    stat(&goal_b, 0.5, 1);
    EXPECT_EQ(chooser.choose_goal(), *listed.begin());
}

TEST_F(PnsConstrainedGoalChooserTest, ChoosingAmongNoGoalsBreaksTheInvariant) {
    ON_CALL(goals, list_active_goals()).WillByDefault(ReturnRef(none));
    EXPECT_THROW(chooser.choose_goal(), std::logic_error);
}
