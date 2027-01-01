#include <array>
#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_weighted_goal_chooser.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockSampleFraction {
    MOCK_METHOD(double, sample_fraction, ());
};

struct MockTryChooseGoal {
    MOCK_METHOD(std::optional<pns_goal_choice>, try_choose_goal, ());
};

struct PnsWeightedGoalChooserTest : public ::testing::Test {
    using mock_t = StrictMock<MockTryChooseGoal>;
    using chooser_t = pns_weighted_goal_chooser<StrictMock<MockSampleFraction>, mock_t, mock_t, mock_t, mock_t>;

    chooser_t make_chooser(std::array<double, 4> weights) {
        return chooser_t{sampler, choosers[0], choosers[1], choosers[2], choosers[3], weights};
    }

    std::optional<pns_goal_choice> choice(size_t chooser_index) {
        return pns_goal_choice{.goal = &goals[chooser_index], .unit = chooser_index == 0};
    }

    goal_lineage goals[4]{{.parent = nullptr, .idx = 0}, {.parent = nullptr, .idx = 1}, {.parent = nullptr, .idx = 2},
                          {.parent = nullptr, .idx = 3}};
    StrictMock<MockSampleFraction> sampler;
    mock_t choosers[4];
};

}

// Weights 4, 3, 2, 1 split the sample's range at 0.4, 0.7 and 0.9.
TEST_F(PnsWeightedGoalChooserTest, TheChooserWhoseShareHoldsTheSampleIsTheOnlyOneAsked) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    const double samples[4] = {0.39, 0.41, 0.89, 0.91};
    for (size_t chooser_index = 0; chooser_index < 4; ++chooser_index) {
        EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(samples[chooser_index]));
        EXPECT_CALL(choosers[chooser_index], try_choose_goal()).WillOnce(Return(choice(chooser_index)));
        EXPECT_EQ(chooser.choose_goal(), choice(chooser_index).value());
    }
}

TEST_F(PnsWeightedGoalChooserTest, ASampleAtTheEdgeOfAShareBelongsToTheNextChooser) {
    chooser_t chooser = make_chooser({5, 5, 0, 0});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.5));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(choice(1)));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}

TEST_F(PnsWeightedGoalChooserTest, TheWeightsNeedNotSumToOne) {
    chooser_t chooser = make_chooser({30, 10, 0, 0});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.74)).WillOnce(Return(0.76));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(choice(0)));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(choice(1)));
    EXPECT_EQ(chooser.choose_goal(), choice(0).value());
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}

// The first chooser gives nothing. The rest, weights 3, 2 and 1, then split the range at 0.5 and 0.833.
TEST_F(PnsWeightedGoalChooserTest, AChooserThatChoosesNothingIsSetAsideAndTheRestShareItsPart) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    InSequence order;
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.1));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.6));
    EXPECT_CALL(choosers[2], try_choose_goal()).WillOnce(Return(choice(2)));
    EXPECT_EQ(chooser.choose_goal(), choice(2).value());
}

TEST_F(PnsWeightedGoalChooserTest, ChoosersAreSetAsideOneAfterAnotherUntilOneChooses) {
    chooser_t chooser = make_chooser({4, 3, 2, 1});
    InSequence order;
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.5));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.99));
    EXPECT_CALL(choosers[3], try_choose_goal()).WillOnce(Return(choice(3)));
    EXPECT_EQ(chooser.choose_goal(), choice(3).value());
}

TEST_F(PnsWeightedGoalChooserTest, AChooserSetAsideIsAskedAgainForTheNextChoice) {
    chooser_t chooser = make_chooser({1, 1, 0, 0});
    InSequence order;
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.1));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.1));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(choice(1)));
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.1));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(choice(0)));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
    EXPECT_EQ(chooser.choose_goal(), choice(0).value());
}

TEST_F(PnsWeightedGoalChooserTest, AChooserOfWeightZeroIsNeverPickedWhileAnotherChooses) {
    chooser_t chooser = make_chooser({0, 1, 0, 1});
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.0)).WillOnce(Return(0.999));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(choice(1)));
    EXPECT_CALL(choosers[3], try_choose_goal()).WillOnce(Return(choice(3)));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
    EXPECT_EQ(chooser.choose_goal(), choice(3).value());
}

TEST_F(PnsWeightedGoalChooserTest, ChoosersOfWeightZeroAreAskedInOrderOnceEveryWeightedOneChoseNothing) {
    chooser_t chooser = make_chooser({1, 0, 0, 0});
    InSequence order;
    EXPECT_CALL(sampler, sample_fraction()).WillOnce(Return(0.3));
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(choosers[2], try_choose_goal()).WillOnce(Return(choice(2)));
    EXPECT_EQ(chooser.choose_goal(), choice(2).value());
}

TEST_F(PnsWeightedGoalChooserTest, WithEveryWeightZeroNothingIsSampledAndTheFirstChooserThatChoosesDecides) {
    chooser_t chooser = make_chooser({0, 0, 0, 0});
    InSequence order;
    EXPECT_CALL(choosers[0], try_choose_goal()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(choosers[1], try_choose_goal()).WillOnce(Return(choice(1)));
    EXPECT_EQ(chooser.choose_goal(), choice(1).value());
}
