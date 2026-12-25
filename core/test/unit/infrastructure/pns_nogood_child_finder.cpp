#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>
#include "infrastructure/pns_nogood_child_finder.hpp"
#include "infrastructure/ra_rule_id_set.hpp"
#include "value_objects/pns_conflict_set.hpp"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(const ra_rule_id_set&, get, (const goal_lineage*), (const));
};

struct MockFindResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, find_resolution_lineage, (const goal_lineage*, rule_id), (const));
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

// The goal has candidates 0, 1, 2 and 3. Candidate 0's child path is a nogood, 1's was walked and is not, 2's was
// never walked, and 3's lineage is not in the pool.
struct PnsNogoodChildFinderTest : public ::testing::Test {
    PnsNogoodChildFinderTest() {
        candidates.insert(0);
        candidates.insert(1);
        candidates.insert(2);
        candidates.insert(3);
        ON_CALL(candidate_rules, get(&goal)).WillByDefault(ReturnRef(candidates));
        ON_CALL(lineages, find_resolution_lineage(&goal, 0)).WillByDefault(Return(&option_0));
        ON_CALL(lineages, find_resolution_lineage(&goal, 1)).WillByDefault(Return(&option_1));
        ON_CALL(lineages, find_resolution_lineage(&goal, 2)).WillByDefault(Return(&option_2));
        ON_CALL(lineages, find_resolution_lineage(&goal, 3)).WillByDefault(Return(nullptr));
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
    pns_conflict_set child_0_failed = pns_conflict_set::of({&child_0});
    ra_rule_id_set candidates;

    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    NiceMock<MockFindResolutionLineage> lineages;
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindPath> paths;
    NiceMock<MockFindNogood> nogoods;
    pns_nogood_child_finder<NiceMock<MockGetGoalCandidateRuleIds>, NiceMock<MockFindResolutionLineage>,
                            NiceMock<MockGetCurrentPath>, NiceMock<MockFindPath>, NiceMock<MockFindNogood>>
        finder{candidate_rules, lineages, cursor, paths, nogoods};

    std::vector<pns_nogood_child> find_all() {
        std::vector<pns_nogood_child> found;
        auto nogood_children = finder.find_nogood_children(&goal);
        while (!nogood_children.done()) {
            nogood_children.resume();
            if (nogood_children.has_yield())
                found.push_back(nogood_children.consume_yield());
        }
        return found;
    }
};

}

TEST_F(PnsNogoodChildFinderTest, OnlyACandidateWhoseChildPathIsANogoodIsYielded) {
    EXPECT_EQ(find_all(), (std::vector<pns_nogood_child>{{.resolution = &option_0, .node = &child_0}}));
}

TEST_F(PnsNogoodChildFinderTest, AGoalWithNoNogoodChildrenYieldsNothing) {
    ON_CALL(nogoods, find_nogood(&child_0)).WillByDefault(Return(nullptr));
    EXPECT_TRUE(find_all().empty());
}

TEST_F(PnsNogoodChildFinderTest, EveryNogoodChildIsYieldedEvenIfTheConsumerEliminatesCandidatesMeanwhile) {
    pns_conflict_set child_1_failed = pns_conflict_set::of({&child_1});
    ON_CALL(nogoods, find_nogood(&child_1)).WillByDefault(Return(&child_1_failed));
    std::vector<pns_nogood_child> found;
    auto nogood_children = finder.find_nogood_children(&goal);
    while (!nogood_children.done()) {
        nogood_children.resume();
        if (!nogood_children.has_yield())
            continue;
        const pns_nogood_child nogood_child = nogood_children.consume_yield();
        candidates.erase(nogood_child.resolution->idx);
        found.push_back(nogood_child);
    }
    EXPECT_EQ(found.size(), 2u);
}

TEST_F(PnsNogoodChildFinderTest, ACandidateWithoutALineageIsSkippedWithoutLookingForItsPath) {
    EXPECT_CALL(paths, find_path(_, _)).Times(AnyNumber());
    EXPECT_CALL(paths, find_path(&current, nullptr)).Times(0);
    find_all();
}
