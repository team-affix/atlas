#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_layered_rule_getter.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/rule.hpp"

using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetProgramRule {
    MOCK_METHOD(const rule*, get_rule, (rule_id), (const));
};

struct MockGetGeneratedRule {
    MOCK_METHOD(const rule*, get_generated_rule, (rule_id), (const));
};

struct PnsLayeredRuleGetterTest : public ::testing::Test {
    expr head{expr::functor{.id = 1, .args = {}}};
    rule found{&head, {}, 0};

    StrictMock<MockGetProgramRule> program;
    StrictMock<MockGetGeneratedRule> generated;
    pns_layered_rule_getter<StrictMock<MockGetProgramRule>, StrictMock<MockGetGeneratedRule>>
        sut{program, generated};
};

}

TEST_F(PnsLayeredRuleGetterTest, AnIdBelowTheGeneratedOnesNamesAProgramRule) {
    EXPECT_CALL(program, get_rule(k_first_generated_rule_id - 1)).WillOnce(Return(&found));
    EXPECT_EQ(sut.get_rule(k_first_generated_rule_id - 1), &found);
}

TEST_F(PnsLayeredRuleGetterTest, AGeneratedIdNamesAGeneratedRule) {
    EXPECT_CALL(generated, get_generated_rule(k_first_generated_rule_id)).WillOnce(Return(&found));
    EXPECT_EQ(sut.get_rule(k_first_generated_rule_id), &found);
}
