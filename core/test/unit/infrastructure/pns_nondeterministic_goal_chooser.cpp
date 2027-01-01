#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_nondeterministic_goal_chooser.hpp"

using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockSampleFraction {
    MOCK_METHOD(double, sample_fraction, ());
};

struct MockChooseGoal {
    MOCK_METHOD(pns_goal_choice, choose_goal, ());
};

struct PnsNondeterministicGoalChooserTest : public ::testing::Test {
    using chooser_t = pns_nondeterministic_goal_chooser<StrictMock<MockSampleFraction>, StrictMock<MockChooseGoal>,
                                                        StrictMock<MockChooseGoal>>;

    goal_lineage first_goal{.parent = nullptr, .idx = 0};
    goal_lineage second_goal{.parent = nullptr, .idx = 1};
    pns_goal_choice first_choice{.goal = &first_goal, .unit = true};
    pns_goal_choice second_choice{.goal = &second_goal, .unit = false};
    StrictMock<MockSampleFraction> sampler;
    StrictMock<MockChooseGoal> first;
    StrictMock<MockChooseGoal> second;
    chooser_t chooser{sampler, first, second, 0.8};
};

}

TEST_F(PnsNondeterministicGoalChooserTest, ASampleBelowTheProbabilityAsksOnlyTheFirstChooser) {
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.79));
    EXPECT_CALL(first, choose_goal()).WillOnce(Return(first_choice));
    EXPECT_EQ(chooser.choose_goal(), first_choice);
}

TEST_F(PnsNondeterministicGoalChooserTest, ASampleAboveTheProbabilityAsksOnlyTheSecondChooser) {
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.81));
    EXPECT_CALL(second, choose_goal()).WillOnce(Return(second_choice));
    EXPECT_EQ(chooser.choose_goal(), second_choice);
}

TEST_F(PnsNondeterministicGoalChooserTest, ASampleEqualToTheProbabilityAsksTheSecondChooser) {
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.8));
    EXPECT_CALL(second, choose_goal()).WillOnce(Return(second_choice));
    EXPECT_EQ(chooser.choose_goal(), second_choice);
}

TEST_F(PnsNondeterministicGoalChooserTest, AProbabilityOfOneAlwaysAsksTheFirstChooser) {
    chooser_t always_first{sampler, first, second, 1.0};
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0)).WillOnce(Return(0.999));
    EXPECT_CALL(first, choose_goal()).Times(2).WillRepeatedly(Return(first_choice));
    EXPECT_EQ(always_first.choose_goal(), first_choice);
    EXPECT_EQ(always_first.choose_goal(), first_choice);
}

TEST_F(PnsNondeterministicGoalChooserTest, AProbabilityOfZeroAlwaysAsksTheSecondChooser) {
    chooser_t always_second{sampler, first, second, 0.0};
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0)).WillOnce(Return(0.999));
    EXPECT_CALL(second, choose_goal()).Times(2).WillRepeatedly(Return(second_choice));
    EXPECT_EQ(always_second.choose_goal(), second_choice);
    EXPECT_EQ(always_second.choose_goal(), second_choice);
}

TEST_F(PnsNondeterministicGoalChooserTest, EachChoiceIsSampledAfresh) {
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.1)).WillOnce(Return(0.9)).WillOnce(Return(0.1));
    EXPECT_CALL(first, choose_goal()).Times(2).WillRepeatedly(Return(first_choice));
    EXPECT_CALL(second, choose_goal()).WillOnce(Return(second_choice));
    EXPECT_EQ(chooser.choose_goal(), first_choice);
    EXPECT_EQ(chooser.choose_goal(), second_choice);
    EXPECT_EQ(chooser.choose_goal(), first_choice);
}
