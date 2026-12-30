#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_query_rule_lookup.hpp"
#include "value_objects/pns_tabling_ids.hpp"

using ::testing::NiceMock;
using ::testing::ReturnRef;

namespace {

struct MockLookupProgramRules {
    MOCK_METHOD(const rule_id_set&, lookup_rule_by_outermost_functor, (uint32_t), (const));
};

struct PnsQueryRuleLookupTest : public ::testing::Test {
    rule_id_set program_rules;

    NiceMock<MockLookupProgramRules> program;
    pns_query_rule_lookup<NiceMock<MockLookupProgramRules>>
        sut{program, 9};
};

}

TEST_F(PnsQueryRuleLookupTest, TheRootGoalMatchesTheQueryOnly) {
    const rule_id_set& rules = sut.lookup_rule_by_outermost_functor(k_task_functor_id);
    EXPECT_EQ(rules.size(), 1u);
    EXPECT_TRUE(rules.contains(9));
}

TEST_F(PnsQueryRuleLookupTest, AnyOtherFunctorIsLookedUpInTheProgram) {
    ON_CALL(program, lookup_rule_by_outermost_functor(3)).WillByDefault(ReturnRef(program_rules));
    EXPECT_EQ(&sut.lookup_rule_by_outermost_functor(3), &program_rules);
}
