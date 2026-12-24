#include <stdexcept>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_constrained_goal_chooser.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockListInActivationOrder {
    MOCK_METHOD(std::vector<const goal_lineage*>, list_in_activation_order, (), (const));
};

struct MockFindSurvivorFraction {
    MOCK_METHOD(double, find_survivor_fraction, (const goal_lineage*), (const));
};

struct MockFindSharedDegree {
    MOCK_METHOD(size_t, find_shared_degree, (const goal_lineage*), (const));
};

struct PnsConstrainedGoalChooserTest : public ::testing::Test {
    goal_lineage first_activated{.parent = nullptr, .idx = 0};
    goal_lineage second_activated{.parent = nullptr, .idx = 1};
    NiceMock<MockListInActivationOrder> goals;
    NiceMock<MockFindSurvivorFraction> fractions;
    NiceMock<MockFindSharedDegree> degrees;
    pns_constrained_goal_chooser<NiceMock<MockListInActivationOrder>, NiceMock<MockFindSurvivorFraction>,
                                 NiceMock<MockFindSharedDegree>>
        chooser{goals, fractions, degrees};

    PnsConstrainedGoalChooserTest() {
        ON_CALL(goals, list_in_activation_order())
            .WillByDefault(Return(std::vector<const goal_lineage*>{&first_activated, &second_activated}));
    }

    void stat(const goal_lineage* gl, double fraction, size_t degree) {
        ON_CALL(fractions, find_survivor_fraction(gl)).WillByDefault(Return(fraction));
        ON_CALL(degrees, find_shared_degree(gl)).WillByDefault(Return(degree));
    }
};

}

TEST_F(PnsConstrainedGoalChooserTest, TheGoalWithFewerSurvivingCandidatesIsChosen) {
    stat(&first_activated, 0.5, 0);
    stat(&second_activated, 0.25, 0);
    EXPECT_EQ(chooser.choose_goal(), &second_activated);
}

TEST_F(PnsConstrainedGoalChooserTest, SharingMoreRepresentativesMakesAGoalMoreConstrained) {
    stat(&first_activated, 0.5, 0);
    stat(&second_activated, 0.5, 1);
    EXPECT_EQ(chooser.choose_goal(), &second_activated);
}

TEST_F(PnsConstrainedGoalChooserTest, TheFractionIsDividedByOnePlusTheDegree) {
    stat(&first_activated, 0.3, 0);
    stat(&second_activated, 1.0, 3);
    EXPECT_EQ(chooser.choose_goal(), &second_activated);
}

TEST_F(PnsConstrainedGoalChooserTest, ATieGoesToTheGoalActivatedFirst) {
    stat(&first_activated, 0.5, 1);
    stat(&second_activated, 0.5, 1);
    EXPECT_EQ(chooser.choose_goal(), &first_activated);
}

TEST_F(PnsConstrainedGoalChooserTest, ChoosingAmongNoGoalsBreaksTheInvariant) {
    ON_CALL(goals, list_in_activation_order()).WillByDefault(Return(std::vector<const goal_lineage*>{}));
    EXPECT_THROW(chooser.choose_goal(), std::logic_error);
}
