#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_tabling_unit_goal_detector.hpp"
#include "infrastructure/ra_rule_id_set.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::_;

namespace {

struct MockDetectUnitGoal {
    MOCK_METHOD(bool, detect, (const goal_lineage*));
};

struct MockIsTabledGoal {
    MOCK_METHOD(bool, is_tabled, (const goal_lineage*), (const));
};

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(const ra_rule_id_set&, get, (const goal_lineage*), (const));
};

struct MockGetRule {
    MOCK_METHOD(const rule*, get_rule, (rule_id), (const));
};

struct PnsTablingUnitGoalDetectorTest : public ::testing::Test {
    PnsTablingUnitGoalDetectorTest() {
        candidates.insert(6);
        ON_CALL(units, detect(_)).WillByDefault(Return(true));
        ON_CALL(candidate_rules, get(&goal)).WillByDefault(ReturnRef(candidates));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    expr head{expr::functor{.id = 1, .args = {}}};
    rule fact{&head, {}, 0};
    rule recursive{&head, {&head}, 0};
    ra_rule_id_set candidates;

    NiceMock<MockDetectUnitGoal> units;
    NiceMock<MockIsTabledGoal> tabled;
    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    NiceMock<MockGetRule> rules;
    pns_tabling_unit_goal_detector<NiceMock<MockDetectUnitGoal>, NiceMock<MockIsTabledGoal>,
                                   NiceMock<MockGetGoalCandidateRuleIds>, NiceMock<MockGetRule>>
        sut{units, tabled, candidate_rules, rules};
};

}

TEST_F(PnsTablingUnitGoalDetectorTest, AGoalWithMoreThanOneCandidateIsNoUnitGoal) {
    ON_CALL(units, detect(&goal)).WillByDefault(Return(false));
    EXPECT_FALSE(sut.detect(&goal));
}

TEST_F(PnsTablingUnitGoalDetectorTest, AnUntabledUnitGoalIsOne) {
    EXPECT_TRUE(sut.detect(&goal));
}

TEST_F(PnsTablingUnitGoalDetectorTest, TheRootGoalIsNeverAUnitGoal) {
    ON_CALL(tabled, is_tabled(&root_goal)).WillByDefault(Return(true));
    EXPECT_FALSE(sut.detect(&root_goal));
}

TEST_F(PnsTablingUnitGoalDetectorTest, ATabledUnitGoalIsOneIfOnlyAFactMatchesIt) {
    ON_CALL(tabled, is_tabled(&goal)).WillByDefault(Return(true));
    ON_CALL(rules, get_rule(6)).WillByDefault(Return(&fact));
    EXPECT_TRUE(sut.detect(&goal));
    ON_CALL(rules, get_rule(6)).WillByDefault(Return(&recursive));
    EXPECT_FALSE(sut.detect(&goal));
}
