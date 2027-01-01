#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <tuple>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/pns_unit_goal_age_index.hpp"

namespace {

struct PnsUnitGoalAgeIndexTest : public ::testing::Test {
    using goals_t = std::vector<const goal_lineage*>;

    // The goals held, oldest first. They are read by erasing them one by one inside a frame that is then popped, so
    // reading leaves the index as it was.
    goals_t held() {
        goals_t in_order;
        index.push_frame();
        while (index.oldest().has_value()) {
            in_order.push_back(index.oldest().value());
            index.try_erase(index.oldest().value());
        }
        index.pop_frame();
        return in_order;
    }

    goals_t goals(std::vector<size_t> numbers) {
        goals_t named;
        for (const size_t number : numbers)
            named.push_back(&gl[number]);
        return named;
    }

    void push_all(std::vector<size_t> numbers) {
        for (const size_t number : numbers)
            index.push(&gl[number]);
    }

    pns_unit_goal_age_index index;
    goal_lineage gl[8]{{nullptr, 0}, {nullptr, 1}, {nullptr, 2}, {nullptr, 3},
                       {nullptr, 4}, {nullptr, 5}, {nullptr, 6}, {nullptr, 7}};
};

}

TEST_F(PnsUnitGoalAgeIndexTest, AnEmptyIndexHasNoOldestGoal) {
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ALoneGoalIsTheOldest) {
    index.push(&gl[0]);
    EXPECT_EQ(index.oldest(), &gl[0]);
    EXPECT_EQ(held(), goals({0}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheGoalPushedFirstIsTheOldest) {
    index.push(&gl[3]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[3]);
    EXPECT_EQ(held(), goals({3, 1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, GoalsAreHeldInTheOrderTheyWerePushed) {
    index.push(&gl[5]);
    index.push(&gl[0]);
    index.push(&gl[7]);
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({5, 0, 7, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AskingForTheOldestTakesNothingOut) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PushingAGoalAlreadyHeldChangesNothing) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PushingTheNewestGoalAgainChangesNothing) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PushingALoneGoalAgainChangesNothing) {
    index.push(&gl[4]);
    index.push(&gl[4]);
    index.push(&gl[4]);
    EXPECT_EQ(index.oldest(), &gl[4]);
    EXPECT_EQ(held(), goals({4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheOrderDoesNotFollowTheGoalsOwnOrder) {
    index.push(&gl[7]);
    index.push(&gl[6]);
    index.push(&gl[5]);
    index.push(&gl[4]);
    EXPECT_EQ(index.oldest(), &gl[7]);
    EXPECT_EQ(held(), goals({7, 6, 5, 4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingFromAnEmptyIndexDoesNothing) {
    index.try_erase(&gl[0]);
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingAGoalNotHeldDoesNothing) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.try_erase(&gl[5]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingTheLoneGoalLeavesTheIndexEmpty) {
    index.push(&gl[3]);
    index.try_erase(&gl[3]);
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingTheOldestMakesTheNextOldestTheOldest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingTheNewestLeavesTheOldestAsItWas) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[3]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingAMiddleGoalKeepsTheOrderOfTheRest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 3, 4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingTwoMiddleGoalsKeepsTheOrderOfTheRest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.try_erase(&gl[2]);
    index.try_erase(&gl[4]);
    EXPECT_EQ(held(), goals({1, 3, 5}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingTheSameGoalTwiceIsTheSameAsOnce) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.try_erase(&gl[1]);
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingEveryGoalOldestFirstEmptiesTheIndex) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[3]);
    index.try_erase(&gl[3]);
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingEveryGoalNewestFirstEmptiesTheIndex) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[3]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.try_erase(&gl[1]);
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingInAnyOrderLeavesTheRestInPushOrder) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.try_erase(&gl[3]);
    index.try_erase(&gl[0]);
    index.try_erase(&gl[5]);
    EXPECT_EQ(held(), goals({1, 2, 4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AGoalErasedAndPushedAgainIsTheNewest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2, 3, 1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ALoneGoalErasedAndPushedAgainIsHeld) {
    index.push(&gl[1]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AMiddleGoalErasedAndPushedAgainIsTheNewest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({1, 3, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheNewestErasedAndPushedAgainStaysTheNewest) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.try_erase(&gl[3]);
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AGoalPushedAgainTwiceAfterErasesIsTheNewestEachTime) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2, 1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushAfterTheIndexWasEmptiedStartsAfresh) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.try_erase(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2, 1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PoppingAFrameWithNothingDoneChangesNothing) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PoppingAFrameOnAnEmptyIndexLeavesItEmpty) {
    index.push_frame();
    index.pop_frame();
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushIsUndone) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushIntoAnEmptyIndexIsUndone) {
    index.push_frame();
    index.push(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.pop_frame();
    EXPECT_FALSE(index.oldest().has_value());
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, SeveralPushesAreUndone) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushOfAGoalAlreadyHeldIsNotUndoneAsAnErase) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.push(&gl[1]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseOfTheOldestIsUndoneAndItIsTheOldestAgain) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseOfAMiddleGoalIsUndoneIntoItsPlace) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[2]);
    EXPECT_EQ(held(), goals({1, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseOfTheNewestIsUndoneIntoItsPlace) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[3]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseOfTheLoneGoalIsUndone) {
    index.push(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[1]);
    EXPECT_FALSE(index.oldest().has_value());
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseOfAGoalNotHeldLeavesNothingToUndo) {
    index.push(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[2]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ASecondEraseOfTheSameGoalLeavesOneEraseToUndo) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[1]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasesOfEveryGoalAreUndoneInOrder) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[2]);
    index.try_erase(&gl[1]);
    index.try_erase(&gl[3]);
    EXPECT_FALSE(index.oldest().has_value());
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasesOldestFirstAreUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[2]);
    index.try_erase(&gl[3]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasesNewestFirstAreUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[3]);
    index.try_erase(&gl[2]);
    index.try_erase(&gl[1]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushThenEraseOfTheSameGoalInAFrameIsUndoneToNothing) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(held(), goals({1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseThenPushOfTheSameGoalInAFrameGivesBackItsOldAge) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 3, 1}));
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEraseThenPushOfAMiddleGoalGivesBackItsOldPlace) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({1, 3, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnErasePushEraseOfTheSameGoalIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.try_erase(&gl[1]);
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnErasePushErasePushOfTheSameGoalIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, PushesAndErasesOfDifferentGoalsAreUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.push(&gl[3]);
    index.try_erase(&gl[1]);
    index.push(&gl[4]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(held(), goals({3, 4}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AFrameThatEmptiesAndRefillsTheIndexIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[5]);
    index.push(&gl[6]);
    EXPECT_EQ(held(), goals({5, 6}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AFrameThatSwapsTheOrderByErasingAndPushingIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ANewGoalPushedBetweenAnEraseAndItsPushAgainIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[3]);
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 3, 1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnInnerFrameIsUndoneAndTheOuterKept) {
    index.push_frame();
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TwoNestedFramesAreUndoneOneAfterTheOther) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.push_frame();
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({1, 2, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ThreeNestedFramesAreUndoneOneAfterTheOther) {
    index.push_frame();
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.push_frame();
    index.push(&gl[3]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnInnerEraseIsUndoneBeforeTheOuterPush) {
    index.push_frame();
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnOuterEraseStaysWhileAnInnerPushIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({2, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnInnerPushAgainOfAnOuterErasedGoalIsUndoneFirst) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnInnerEraseOfAGoalPushedInTheOuterFrameIsUndone) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[2]);
    EXPECT_EQ(held(), goals({1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnInnerEraseOfAGoalPushedAgainInTheOuterFrameIsUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[1]);
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({2, 1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, FramesSideBySideAreEachUndone) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.pop_frame();
    index.push_frame();
    index.push(&gl[3]);
    index.pop_frame();
    index.push_frame();
    index.try_erase(&gl[1]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, FourFramesDeepEachErasingOneGoalAreUndone) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[4]);
    EXPECT_FALSE(index.oldest().has_value());
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[4]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[3]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[2]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2, 3, 4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, FourFramesDeepEachPushingOneGoalAreUndone) {
    index.push_frame();
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.push_frame();
    index.push(&gl[3]);
    index.push_frame();
    index.push(&gl[4]);
    EXPECT_EQ(held(), goals({1, 2, 3, 4}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnEmptyInnerFrameBetweenActionsChangesNothing) {
    index.push(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.pop_frame();
    index.push(&gl[2]);
    index.push_frame();
    index.pop_frame();
    EXPECT_EQ(held(), goals({2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushAfterAnUndoneEraseIsNewerThanTheGoalPutBack) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.pop_frame();
    index.push(&gl[3]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, APushAfterAnUndonePushTakesItsPlaceAsTheNewest) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.pop_frame();
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({1, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheUndonePushedGoalCanBePushedAgain) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.pop_frame();
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AGoalPutBackByAnUndoCanBeErasedAgain) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.pop_frame();
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[2]);
    EXPECT_EQ(held(), goals({2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AGoalPutBackByAnUndoAndErasedAgainCanBePutBackAgain) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.pop_frame();
    index.push_frame();
    index.try_erase(&gl[1]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AGoalPushedAfterAnUndoIsNewerThanEveryGoalPutBack) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[2]);
    index.try_erase(&gl[3]);
    index.pop_frame();
    index.push(&gl[4]);
    EXPECT_EQ(held(), goals({1, 2, 3, 4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingAndPushingAfterAnUndoKeepsPushOrder) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[2]);
    index.pop_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    EXPECT_EQ(held(), goals({2, 3, 1}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheSameFrameWorkDoneTwiceIsUndoneTwice) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[3]);
    index.pop_frame();
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({2, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({1, 2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, AnUndoneEraseDoesNotReorderGoalsPushedBeforeTheFrame) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[3]);
    index.push(&gl[1]);
    index.push(&gl[3]);
    EXPECT_EQ(held(), goals({0, 2, 1, 3}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({0, 1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, WorkOutsideAnyFrameStaysAfterFramesComeAndGo) {
    index.push(&gl[1]);
    index.push_frame();
    index.push(&gl[2]);
    index.pop_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.push(&gl[3]);
    index.pop_frame();
    index.push(&gl[4]);
    EXPECT_EQ(index.oldest(), &gl[4]);
    EXPECT_EQ(held(), goals({4}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasesOutsideAnyFrameAreKept) {
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.try_erase(&gl[1]);
    index.push_frame();
    index.push(&gl[3]);
    index.pop_frame();
    EXPECT_EQ(held(), goals({2}));
}

TEST_F(PnsUnitGoalAgeIndexTest, EightGoalsAreHeldInPushOrder) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.push(&gl[6]);
    index.push(&gl[7]);
    EXPECT_EQ(held(), goals({0, 1, 2, 3, 4, 5, 6, 7}));
}

TEST_F(PnsUnitGoalAgeIndexTest, EightGoalsPushedInReverseAreHeldInThatOrder) {
    index.push(&gl[7]);
    index.push(&gl[6]);
    index.push(&gl[5]);
    index.push(&gl[4]);
    index.push(&gl[3]);
    index.push(&gl[2]);
    index.push(&gl[1]);
    index.push(&gl[0]);
    EXPECT_EQ(held(), goals({7, 6, 5, 4, 3, 2, 1, 0}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingEveryOtherGoalOfEightKeepsTheRestInOrder) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.push(&gl[6]);
    index.push(&gl[7]);
    index.try_erase(&gl[0]);
    index.try_erase(&gl[2]);
    index.try_erase(&gl[4]);
    index.try_erase(&gl[6]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(held(), goals({1, 3, 5, 7}));
}

TEST_F(PnsUnitGoalAgeIndexTest, ErasingEveryOtherGoalOfEightIsUndone) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.push(&gl[6]);
    index.push(&gl[7]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.try_erase(&gl[3]);
    index.try_erase(&gl[5]);
    index.try_erase(&gl[7]);
    EXPECT_EQ(held(), goals({0, 2, 4, 6}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({0, 1, 2, 3, 4, 5, 6, 7}));
}

TEST_F(PnsUnitGoalAgeIndexTest, RotatingTheOldestToTheBackEightTimesGivesTheFirstOrder) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    index.push(&gl[5]);
    index.push(&gl[6]);
    index.push(&gl[7]);
    index.try_erase(&gl[0]);
    index.push(&gl[0]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    index.try_erase(&gl[3]);
    index.push(&gl[3]);
    index.try_erase(&gl[4]);
    index.push(&gl[4]);
    index.try_erase(&gl[5]);
    index.push(&gl[5]);
    index.try_erase(&gl[6]);
    index.push(&gl[6]);
    index.try_erase(&gl[7]);
    index.push(&gl[7]);
    EXPECT_EQ(held(), goals({0, 1, 2, 3, 4, 5, 6, 7}));
}

TEST_F(PnsUnitGoalAgeIndexTest, RotatingTheOldestToTheBackThreeTimesIsUndone) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push_frame();
    index.try_erase(&gl[0]);
    index.push(&gl[0]);
    index.try_erase(&gl[1]);
    index.push(&gl[1]);
    index.try_erase(&gl[2]);
    index.push(&gl[2]);
    EXPECT_EQ(held(), goals({3, 0, 1, 2}));
    index.pop_frame();
    EXPECT_EQ(held(), goals({0, 1, 2, 3}));
}

TEST_F(PnsUnitGoalAgeIndexTest, TheOldestIsRightAfterEachOfManyErases) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push(&gl[3]);
    index.push(&gl[4]);
    EXPECT_EQ(index.oldest(), &gl[0]);
    index.try_erase(&gl[0]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.try_erase(&gl[1]);
    EXPECT_EQ(index.oldest(), &gl[3]);
    index.try_erase(&gl[3]);
    EXPECT_EQ(index.oldest(), &gl[4]);
    index.try_erase(&gl[4]);
    EXPECT_FALSE(index.oldest().has_value());
}

TEST_F(PnsUnitGoalAgeIndexTest, TheOldestIsRightAfterEachUndoOfManyErases) {
    index.push(&gl[0]);
    index.push(&gl[1]);
    index.push(&gl[2]);
    index.push_frame();
    index.try_erase(&gl[0]);
    index.push_frame();
    index.try_erase(&gl[1]);
    index.push_frame();
    index.try_erase(&gl[2]);
    EXPECT_FALSE(index.oldest().has_value());
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[2]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[1]);
    index.pop_frame();
    EXPECT_EQ(index.oldest(), &gl[0]);
}

TEST_F(PnsUnitGoalAgeIndexTest, TwoIndexesDoNotShareTheirGoals) {
    pns_unit_goal_age_index other;
    index.push(&gl[1]);
    other.push(&gl[2]);
    index.try_erase(&gl[2]);
    EXPECT_EQ(index.oldest(), &gl[1]);
    EXPECT_EQ(other.oldest(), &gl[2]);
}

TEST_F(PnsUnitGoalAgeIndexTest, ManyGoalsPushedAndErasedOverAndOverStayInPushOrder) {
    static constexpr size_t k_goal_count = 500;
    std::vector<goal_lineage> many;
    for (size_t number = 0; number < k_goal_count; ++number)
        many.push_back(goal_lineage{nullptr, number});
    for (size_t round = 0; round < 3; ++round) {
        for (const goal_lineage& goal : many)
            index.push(&goal);
        for (size_t number = 0; number < k_goal_count; number += 2)
            index.try_erase(&many[number]);
        for (size_t number = 1; number < k_goal_count; number += 2) {
            ASSERT_EQ(index.oldest(), &many[number]);
            index.try_erase(&many[number]);
        }
        ASSERT_FALSE(index.oldest().has_value());
    }
}

TEST_F(PnsUnitGoalAgeIndexTest, AFrameOfManyPushesAndErasesIsUndoneWhole) {
    static constexpr size_t k_goal_count = 300;
    std::vector<goal_lineage> many;
    for (size_t number = 0; number < k_goal_count; ++number)
        many.push_back(goal_lineage{nullptr, number});
    for (size_t number = 0; number < k_goal_count / 2; ++number)
        index.push(&many[number]);
    index.push_frame();
    for (size_t number = 0; number < k_goal_count / 2; number += 3)
        index.try_erase(&many[number]);
    for (size_t number = k_goal_count / 2; number < k_goal_count; ++number)
        index.push(&many[number]);
    for (size_t number = 0; number < k_goal_count / 2; number += 3)
        index.push(&many[number]);
    index.pop_frame();
    const goals_t left = held();
    ASSERT_EQ(left.size(), k_goal_count / 2);
    for (size_t number = 0; number < k_goal_count / 2; ++number)
        EXPECT_EQ(left[number], &many[number]);
}

namespace {

// How the random steps are mixed: out of a hundred, how many push a goal, erase one, push a frame and pop one.
struct step_mix {
    uint32_t push_share;
    uint32_t erase_share;
    uint32_t push_frame_share;
};

// Runs the index beside a plain model of it through random steps and compares them after every step. The model is a
// list of the goals held, oldest first, and a copy of that list taken at every frame pushed.
struct PnsUnitGoalAgeIndexModelTest : public ::testing::TestWithParam<std::tuple<uint32_t, size_t>> {
    using goals_t = std::vector<const goal_lineage*>;

    static constexpr size_t k_step_count = 400;
    static constexpr size_t k_goal_count = 16;

    PnsUnitGoalAgeIndexModelTest() {
        for (size_t number = 0; number < k_goal_count; ++number)
            pool.push_back(goal_lineage{nullptr, number});
    }

    goals_t held() {
        goals_t in_order;
        index.push_frame();
        while (index.oldest().has_value()) {
            in_order.push_back(index.oldest().value());
            index.try_erase(index.oldest().value());
        }
        index.pop_frame();
        return in_order;
    }

    void push_in_model(const goal_lineage* goal) {
        for (const goal_lineage* held_goal : model)
            if (held_goal == goal)
                return;
        model.push_back(goal);
    }

    void erase_in_model(const goal_lineage* goal) {
        for (size_t place = 0; place < model.size(); ++place) {
            if (model[place] != goal)
                continue;
            model.erase(model.begin() + static_cast<std::ptrdiff_t>(place));
            return;
        }
    }

    pns_unit_goal_age_index index;
    std::vector<goal_lineage> pool;
    goals_t model;
    std::vector<goals_t> model_frames;
};

constexpr step_mix k_step_mixes[5]{
    {.push_share = 40, .erase_share = 40, .push_frame_share = 10},   // even
    {.push_share = 65, .erase_share = 15, .push_frame_share = 10},   // mostly full
    {.push_share = 15, .erase_share = 65, .push_frame_share = 10},   // mostly empty
    {.push_share = 25, .erase_share = 25, .push_frame_share = 35},   // deep frames
    {.push_share = 30, .erase_share = 30, .push_frame_share = 15}};  // frames popped often

}

TEST_P(PnsUnitGoalAgeIndexModelTest, TheIndexAgreesWithAPlainModelAfterEveryRandomStep) {
    std::mt19937 engine{std::get<0>(GetParam())};
    const step_mix mix = k_step_mixes[std::get<1>(GetParam())];
    for (size_t step = 0; step < k_step_count; ++step) {
        const uint32_t draw = std::uniform_int_distribution<uint32_t>(0, 99)(engine);
        const goal_lineage* goal = &pool[std::uniform_int_distribution<size_t>(0, k_goal_count - 1)(engine)];
        const bool pushes = draw < mix.push_share;
        const bool erases = !pushes && draw < mix.push_share + mix.erase_share;
        const bool pushes_frame = !pushes && !erases && draw < mix.push_share + mix.erase_share + mix.push_frame_share;
        const bool pops_frame = !pushes && !erases && !pushes_frame && !model_frames.empty();
        if (pushes) {
            index.push(goal);
            push_in_model(goal);
        }
        if (erases) {
            index.try_erase(goal);
            erase_in_model(goal);
        }
        if (pushes_frame) {
            index.push_frame();
            model_frames.push_back(model);
        }
        if (pops_frame) {
            index.pop_frame();
            model = model_frames.back();
            model_frames.pop_back();
        }
        ASSERT_EQ(index.oldest().has_value(), !model.empty()) << "step " << step;
        if (!model.empty())
            ASSERT_EQ(index.oldest().value(), model.front()) << "step " << step;
        ASSERT_EQ(held(), model) << "step " << step;
    }
    while (!model_frames.empty()) {
        index.pop_frame();
        model = model_frames.back();
        model_frames.pop_back();
        ASSERT_EQ(held(), model);
    }
}

INSTANTIATE_TEST_SUITE_P(SeedsAndMixes, PnsUnitGoalAgeIndexModelTest,
                         ::testing::Combine(::testing::Range(uint32_t{0}, uint32_t{60}),
                                            ::testing::Range(size_t{0}, size_t{5})));
