#include <set>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_random_turn_goal_chooser.hpp"

using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockListActiveGoals {
    MOCK_METHOD((const std::set<const goal_lineage*>&), list_active_goals, (), (const));
};

struct MockSampleIndex {
    MOCK_METHOD(size_t, sample_index, (size_t));
};

struct PnsRandomTurnGoalChooserTest : public ::testing::Test {
    PnsRandomTurnGoalChooserTest() {
        ON_CALL(lister, list_active_goals()).WillByDefault(ReturnRef(active));
    }

    goal_lineage goals[3]{{.parent = nullptr, .idx = 0}, {.parent = nullptr, .idx = 1}, {.parent = nullptr, .idx = 2}};
    std::set<const goal_lineage*> active{&goals[0], &goals[1], &goals[2]};
    ::testing::NiceMock<MockListActiveGoals> lister;
    MockSampleIndex sampler;
    pns_random_turn_goal_chooser<::testing::NiceMock<MockListActiveGoals>, MockSampleIndex> chooser{lister, sampler};
};

}

TEST_F(PnsRandomTurnGoalChooserTest, TheIndexIsSampledAmongAllActiveGoals) {
    EXPECT_CALL(sampler, sample_index(3)).WillOnce(Return(0));
    chooser.choose_goal();
}

TEST_F(PnsRandomTurnGoalChooserTest, TheGoalAtTheSampledIndexTakesItsTurn) {
    EXPECT_CALL(sampler, sample_index(3)).WillOnce(Return(0)).WillOnce(Return(1)).WillOnce(Return(2));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &goals[0], .unit = false}));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &goals[1], .unit = false}));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &goals[2], .unit = false}));
}

TEST_F(PnsRandomTurnGoalChooserTest, ALoneActiveGoalIsChosen) {
    active = {&goals[1]};
    EXPECT_CALL(sampler, sample_index(1)).WillOnce(Return(0));
    EXPECT_EQ(chooser.choose_goal(), (pns_goal_choice{.goal = &goals[1], .unit = false}));
}
