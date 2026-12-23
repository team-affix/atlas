#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_nogood_filter.hpp"
#include "infrastructure/ra_rule_id_set.hpp"
#include "value_objects/pns_conflict_set.hpp"

using ::testing::_;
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

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindPath {
    MOCK_METHOD(const pns_path*, find_path, (const pns_path*, const resolution_lineage*), (const));
};

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

struct MockRemoveHead {
    MOCK_METHOD(void, remove_head, (const resolution_lineage*));
};

struct MockDeactivateCandidate {
    MOCK_METHOD(void, deactivate, (const resolution_lineage*));
};

struct MockAddNogoodElimination {
    MOCK_METHOD(void, add_nogood_elimination, (const goal_lineage*, const pns_path*));
};

// The goal has candidates 0, 1 and 2. Candidate 0's child path is a nogood, 1's was walked and is not, and 2's was
// never walked.
struct PnsNogoodFilterTest : public ::testing::Test {
    PnsNogoodFilterTest() {
        candidates.insert(0);
        candidates.insert(1);
        candidates.insert(2);
        ON_CALL(candidate_rules, get(&goal)).WillByDefault(ReturnRef(candidates));
        ON_CALL(lineages, make_resolution_lineage(&goal, 0)).WillByDefault(Return(&option_0));
        ON_CALL(lineages, make_resolution_lineage(&goal, 1)).WillByDefault(Return(&option_1));
        ON_CALL(lineages, make_resolution_lineage(&goal, 2)).WillByDefault(Return(&option_2));
        ON_CALL(cursor, current()).WillByDefault(Return(&current));
        ON_CALL(paths, find_path(_, _)).WillByDefault(Return(nullptr));
        ON_CALL(paths, find_path(&current, &option_0)).WillByDefault(Return(&child_0));
        ON_CALL(paths, find_path(&current, &option_1)).WillByDefault(Return(&child_1));
        ON_CALL(nogoods, find_nogood(_)).WillByDefault(Return(nullptr));
        ON_CALL(nogoods, find_nogood(&child_0)).WillByDefault(Return(&child_0_failed));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage option_0{.parent = &goal, .idx = 0};
    resolution_lineage option_1{.parent = &goal, .idx = 1};
    resolution_lineage option_2{.parent = &goal, .idx = 2};
    pns_path current{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path child_0{.parent = &current, .resolution = &option_0, .depth = 2};
    pns_path child_1{.parent = &current, .resolution = &option_1, .depth = 2};
    pns_conflict_set child_0_failed{.decisions = {&child_0}};
    ra_rule_id_set candidates;

    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    NiceMock<MockMakeResolutionLineage> lineages;
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindPath> paths;
    NiceMock<MockFindNogood> nogoods;
    StrictMock<MockRemoveHead> heads;
    StrictMock<MockDeactivateCandidate> deactivator;
    StrictMock<MockAddNogoodElimination> eliminations;
    pns_nogood_filter<NiceMock<MockGetGoalCandidateRuleIds>, NiceMock<MockMakeResolutionLineage>,
                      NiceMock<MockGetCurrentPath>, NiceMock<MockFindPath>, NiceMock<MockFindNogood>,
                      StrictMock<MockRemoveHead>, StrictMock<MockDeactivateCandidate>,
                      StrictMock<MockAddNogoodElimination>>
        filter{candidate_rules, lineages, cursor, paths, nogoods, heads, deactivator, eliminations};
};

}

TEST_F(PnsNogoodFilterTest, OnlyACandidateWhoseChildPathIsANogoodIsEliminatedAndRecorded) {
    EXPECT_CALL(heads, remove_head(&option_0));
    EXPECT_CALL(deactivator, deactivate(&option_0));
    EXPECT_CALL(eliminations, add_nogood_elimination(&goal, &child_0));
    filter.filter_nogoods(&goal);
}

TEST_F(PnsNogoodFilterTest, AGoalWithNoNogoodChildrenKeepsEveryCandidate) {
    ON_CALL(nogoods, find_nogood(&child_0)).WillByDefault(Return(nullptr));
    filter.filter_nogoods(&goal);
}
