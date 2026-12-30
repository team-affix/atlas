#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_generated_rules.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/rule.hpp"

namespace {

struct PnsGeneratedRulesTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_generated_rules rules;
};

}

TEST_F(PnsGeneratedRulesTest, RulesAreNumberedFromTheFirstGeneratedId) {
    EXPECT_EQ(rules.push_rule(rule{&call, {}, 0}), k_first_generated_rule_id);
    EXPECT_EQ(rules.push_rule(rule{&other_call, {}, 0}), k_first_generated_rule_id + 1);
}

TEST_F(PnsGeneratedRulesTest, ARuleKeepsItsAddressAndContentAsMoreArePushed) {
    const rule_id first = rules.push_rule(rule{&call, {&other_call}, 2});
    const rule* before = rules.get_generated_rule(first);
    for (size_t pushed = 0; pushed < 1000; ++pushed)
        rules.push_rule(rule{&other_call, {}, 0});
    EXPECT_EQ(rules.get_generated_rule(first), before);
    EXPECT_EQ(*before, (rule{&call, {&other_call}, 2}));
}
