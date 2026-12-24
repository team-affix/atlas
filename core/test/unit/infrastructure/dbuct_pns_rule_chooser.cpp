#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_rule_chooser.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockChoose {
    MOCK_METHOD(mcts_choice, choose, (const std::vector<mcts_choice>&, const std::vector<mcts_choice>&));
};

struct DbuctPnsRuleChooserTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage option_2{.parent = &goal, .idx = 2};
    resolution_lineage option_5{.parent = &goal, .idx = 5};
    std::vector<mcts_choice> rules{mcts_choice{rule_id{2}}, mcts_choice{rule_id{5}}};
    NiceMock<MockChoose> dbuct;
    dbuct_pns_rule_chooser<NiceMock<MockChoose>> chooser{dbuct};
};

}

TEST_F(DbuctPnsRuleChooserTest, DbuctChoosesAmongTheOptionsRulesAndTheOptionWithThatRuleIsReturned) {
    EXPECT_CALL(dbuct, choose(rules, rules)).WillOnce(Return(mcts_choice{rule_id{5}}));
    EXPECT_EQ(chooser.choose_option({&option_2, &option_5}), &option_5);
}

TEST_F(DbuctPnsRuleChooserTest, AChoiceThatIsNoOptionBreaksTheInvariant) {
    EXPECT_CALL(dbuct, choose(rules, rules)).WillOnce(Return(mcts_choice{rule_id{9}}));
    EXPECT_THROW(chooser.choose_option({&option_2, &option_5}), std::logic_error);
}
