#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_goal_candidates_eliminator.hpp"
#include "infrastructure/ra_rule_id_set.hpp"
#include "value_objects/lineage.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(const ra_rule_id_set&, get, (const goal_lineage*), (const));
};

struct MockMakeResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, make_resolution_lineage, (const goal_lineage*, rule_id));
};

struct MockRemoveHead {
    MOCK_METHOD(void, remove_head, (const resolution_lineage*));
};

struct MockDeactivateCandidate {
    MOCK_METHOD(void, deactivate, (const resolution_lineage*));
};

struct PnsGoalCandidatesEliminatorTest : public ::testing::Test {
    PnsGoalCandidatesEliminatorTest() {
        ON_CALL(candidate_rules, get(&goal)).WillByDefault(ReturnRef(candidates));
        ON_CALL(lineages, make_resolution_lineage(&goal, 1)).WillByDefault(Return(&option_1));
        ON_CALL(lineages, make_resolution_lineage(&goal, 2)).WillByDefault(Return(&option_2));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    resolution_lineage option_1{.parent = &goal, .idx = 1};
    resolution_lineage option_2{.parent = &goal, .idx = 2};
    ra_rule_id_set candidates;

    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    NiceMock<MockMakeResolutionLineage> lineages;
    StrictMock<MockRemoveHead> heads;
    StrictMock<MockDeactivateCandidate> candidates_off;
    pns_goal_candidates_eliminator<NiceMock<MockGetGoalCandidateRuleIds>, NiceMock<MockMakeResolutionLineage>,
                                   StrictMock<MockRemoveHead>, StrictMock<MockDeactivateCandidate>>
        sut{candidate_rules, lineages, heads, candidates_off};
};

}

TEST_F(PnsGoalCandidatesEliminatorTest, AGoalWithoutCandidatesIsLeftAlone) {
    sut.eliminate_candidates(&goal);
}

TEST_F(PnsGoalCandidatesEliminatorTest, EveryCandidateLosesItsHeadAndIsDeactivated) {
    candidates.insert(1);
    candidates.insert(2);
    EXPECT_CALL(heads, remove_head(&option_1));
    EXPECT_CALL(candidates_off, deactivate(&option_1));
    EXPECT_CALL(heads, remove_head(&option_2));
    EXPECT_CALL(candidates_off, deactivate(&option_2));
    sut.eliminate_candidates(&goal);
}
