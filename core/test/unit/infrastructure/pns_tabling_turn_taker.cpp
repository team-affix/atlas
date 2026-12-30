#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_tabling_turn_taker.hpp"
#include "value_objects/lineage.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockIsTabledGoal {
    MOCK_METHOD(bool, is_tabled, (const goal_lineage*), (const));
};

struct MockTakeAnswerTurn {
    MOCK_METHOD(std::optional<const resolution_lineage*>, take_turn, (const goal_lineage*));
};

struct MockTakeRuleTurn {
    MOCK_METHOD(std::optional<const resolution_lineage*>, take_turn, (const goal_lineage*));
};

struct PnsTablingTurnTakerTest : public ::testing::Test {
    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};

    NiceMock<MockIsTabledGoal> tabled;
    StrictMock<MockTakeAnswerTurn> answer_turns;
    StrictMock<MockTakeRuleTurn> rule_turns;
    pns_tabling_turn_taker<NiceMock<MockIsTabledGoal>, StrictMock<MockTakeAnswerTurn>,
                           StrictMock<MockTakeRuleTurn>>
        sut{tabled, answer_turns, rule_turns};
};

}

TEST_F(PnsTablingTurnTakerTest, ATabledGoalTakesItsTurnThroughItsTable) {
    ON_CALL(tabled, is_tabled(&goal)).WillByDefault(Return(true));
    EXPECT_CALL(answer_turns, take_turn(&goal)).WillOnce(Return(&step));
    EXPECT_EQ(sut.take_turn(&goal), std::optional<const resolution_lineage*>{&step});
}

TEST_F(PnsTablingTurnTakerTest, AnyOtherGoalTakesItsTurnThroughTheRules) {
    EXPECT_CALL(rule_turns, take_turn(&goal)).WillOnce(Return(std::nullopt));
    EXPECT_FALSE(sut.take_turn(&goal).has_value());
}
