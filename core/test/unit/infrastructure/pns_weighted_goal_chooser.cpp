#include <array>
#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_weighted_goal_chooser.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockSampleFraction {
    MOCK_METHOD(double, sample_fraction, ());
};

struct MockChooseGoal {
    MOCK_METHOD(std::optional<pns_goal_choice>, choose_goal, ());
};

struct PnsWeightedGoalChooserTest : public ::testing::Test {
    using mock_t = NiceMock<MockChooseGoal>;
    using chooser_t = pns_weighted_goal_chooser<StrictMock<MockSampleFraction>, mock_t, mock_t, mock_t, mock_t>;

    PnsWeightedGoalChooserTest() {
        for (size_t chooser_index = 0; chooser_index < 4; ++chooser_index)
            ON_CALL(choosers[chooser_index], choose_goal()).WillByDefault(Return(choice(chooser_index)));
    }

    chooser_t make_chooser(std::array<double, 4> weights) {
        return chooser_t{sampler, choosers[0], choosers[1], choosers[2], choosers[3], weights};
    }

    std::optional<pns_goal_choice> choice(size_t chooser_index) {
        return pns_goal_choice{.goal = &goals[chooser_index], .unit = chooser_index == 0};
    }

    void choose_nothing(size_t chooser_index) {
        ON_CALL(choosers[chooser_index], choose_goal()).WillByDefault(Return(std::nullopt));
    }

    goal_lineage goals[4]{{.parent = nullptr, .idx = 0}, {.parent = nullptr, .idx = 1}, {.parent = nullptr, .idx = 2},
                          {.parent = nullptr, .idx = 3}};
    StrictMock<MockSampleFraction> sampler;
    mock_t choosers[4];
};

}

TEST_F(PnsWeightedGoalChooserTest, EveryChooserIsAskedOnceAndBeforeTheSample) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    InSequence order;
    for (size_t chooser_index = 0; chooser_index < 4; ++chooser_index)
        EXPECT_CALL(choosers[chooser_index], choose_goal()).WillOnce(Return(choice(chooser_index)));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0));
    chooser.choose_goal();
}

// Weights 4, 3, 2, 1 split the sample's range at 0.4, 0.7 and 0.9.
TEST_F(PnsWeightedGoalChooserTest, TheGoalOfTheChooserWhoseShareHoldsTheSampleIsChosen) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    EXPECT_CALL(sampler, sample_fraction())
        .WillOnce(Return(0.39)).WillOnce(Return(0.41)).WillOnce(Return(0.89)).WillOnce(Return(0.91));
    for (size_t chooser_index = 0; chooser_index < 4; ++chooser_index)
        EXPECT_EQ(chooser.choose_goal(), choice(chooser_index).value());
}

TEST_F(PnsWeightedGoalChooserTest, ASampleAtTheEdgeOfAShareBelongsToTheNextChooser) {
    chooser_t chooser = make_chooser({5, 5, 0, 0});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.5));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}

TEST_F(PnsWeightedGoalChooserTest, TheWeightsNeedNotSumToOne) {
    chooser_t chooser = make_chooser({30, 10, 0, 0});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.74)).WillOnce(Return(0.76));
    EXPECT_EQ(chooser.choose_goal(), choice(0).value());
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}

// The first chooser gives nothing. The rest, weights 3, 2 and 1, split the range at 0.5 and 0.833.
TEST_F(PnsWeightedGoalChooserTest, TheChoosersThatChoseAGoalShareThePartOfOneThatChoseNothing) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    choose_nothing(0);
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.49)).WillOnce(Return(0.6)).WillOnce(Return(0.84));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
    EXPECT_EQ(chooser.choose_goal(), choice(2).value());
    EXPECT_EQ(chooser.choose_goal(), choice(3).value());
}

TEST_F(PnsWeightedGoalChooserTest, OneSampleIsTakenHoweverManyChoosersChoseNothing) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    choose_nothing(0);
    choose_nothing(1);
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.99));
    EXPECT_EQ(chooser.choose_goal(), choice(3).value());
}

TEST_F(PnsWeightedGoalChooserTest, AChooserOfWeightZeroIsNotPickedWhileAWeightedOneChoseAGoal) {
    chooser_t chooser = make_chooser({0, 1, 0, 1});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0)).WillOnce(Return(0.999));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
    EXPECT_EQ(chooser.choose_goal(), choice(3).value());
}

TEST_F(PnsWeightedGoalChooserTest, TheFirstGoalOfAChooserOfWeightZeroIsTakenUnsampledOnceNoWeightedOneChose) {
    chooser_t chooser = make_chooser({1, 0, 0, 0});
    choose_nothing(0);
    choose_nothing(1);
    EXPECT_CALL(sampler, sample_fraction()).Times(0);
    EXPECT_EQ(chooser.choose_goal(), choice(2).value());
}

TEST_F(PnsWeightedGoalChooserTest, WithEveryWeightZeroTheFirstChooserThatChoseDecides) {
    chooser_t chooser = make_chooser({0, 0, 0, 0});
    choose_nothing(0);
    EXPECT_CALL(sampler, sample_fraction()).Times(0);
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}
