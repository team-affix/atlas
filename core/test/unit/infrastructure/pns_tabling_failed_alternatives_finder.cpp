#include <optional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_tabling_failed_alternatives_finder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/pns_turn_record.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*));
};

struct MockIsQueryComplete {
    MOCK_METHOD(bool, is_complete, (const goal_lineage*), (const));
};

struct MockFindTableRead {
    MOCK_METHOD(const pns_table_read*, find_table_read, (const goal_lineage*), (const));
};

struct MockGetAnswers {
    MOCK_METHOD(const std::vector<rule_id>&, get_answers, (const expr*), (const));
};

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockFindPath {
    MOCK_METHOD(const pns_path*, find_path, (const pns_path*, const resolution_lineage*), (const));
};

struct PnsTablingFailedAlternativesFinderTest : public ::testing::Test {
    PnsTablingFailedAlternativesFinderTest() {
        alternative_reasons = pns_conflict_set::of({&earlier, &alternative});
        ON_CALL(nogoods, find_nogood(&decision)).WillByDefault(Return(&reasons));
        ON_CALL(nogoods, find_nogood(&alternative)).WillByDefault(Return(&alternative_reasons));
        ON_CALL(nogoods, find_nogood(&task_node)).WillByDefault(Return(&reasons));
        ON_CALL(reads, find_table_read(&goal)).WillByDefault(Return(&read));
        ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(two_answers));
        ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(&turn));
        ON_CALL(paths, find_path(&earlier, &other)).WillByDefault(Return(&alternative));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    resolution_lineage chosen{.parent = &goal, .idx = 5};
    resolution_lineage other{.parent = &goal, .idx = 6};
    resolution_lineage awaited{.parent = &goal, .idx = k_awaited_rule_id};
    pns_path task_node{.parent = nullptr, .resolution = &task, .depth = 1};
    pns_path earlier{.parent = &task_node, .resolution = &step, .depth = 2};
    pns_path decision{.parent = &earlier, .resolution = &chosen, .depth = 3};
    pns_path alternative{.parent = &earlier, .resolution = &other, .depth = 3};
    pns_turn_record turn{.options = {&chosen, &other, &awaited}, .turn_count = 2, .decision_count = 2};
    pns_conflict_set reasons;
    pns_conflict_set alternative_reasons;
    std::vector<rule_id> two_answers{5, 6};
    std::vector<rule_id> three_answers{5, 6, 7};
    pns_table_read read{.call = &call, .answer_count = 2};

    NiceMock<MockFindNogood> nogoods;
    NiceMock<MockIsQueryComplete> completion;
    NiceMock<MockFindTableRead> reads;
    NiceMock<MockGetAnswers> answers;
    NiceMock<MockFindTurn> turns;
    NiceMock<MockFindPath> paths;
    pns_tabling_failed_alternatives_finder<NiceMock<MockFindNogood>, NiceMock<MockIsQueryComplete>,
                                           NiceMock<MockFindTableRead>, NiceMock<MockGetAnswers>,
                                           NiceMock<MockFindTurn>, NiceMock<MockFindPath>>
        sut{nogoods, completion, reads, answers, turns, paths};
};

}

TEST_F(PnsTablingFailedAlternativesFinderTest, OnceEveryAnswerHasFailedTheirReasonsAreMergedWithoutTheirOwnNodes) {
    EXPECT_EQ(sut.find_failed_alternatives(&decision),
              std::optional<pns_conflict_set>{pns_conflict_set::of({&earlier})});
}

TEST_F(PnsTablingFailedAlternativesFinderTest, AnAnswerNeverTriedIsOpen) {
    ON_CALL(paths, find_path(&earlier, &other)).WillByDefault(Return(nullptr));
    EXPECT_FALSE(sut.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsTablingFailedAlternativesFinderTest, AnAnswerThatHasNotFailedIsOpen) {
    ON_CALL(nogoods, find_nogood(&alternative)).WillByDefault(Return(nullptr));
    EXPECT_FALSE(sut.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsTablingFailedAlternativesFinderTest, ATableThatHasGrownLeavesItsNewAnswersOpen) {
    ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(three_answers));
    EXPECT_FALSE(sut.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsTablingFailedAlternativesFinderTest, ADecisionWhoseOwnFailureNoLongerStandsIsOpen) {
    ON_CALL(nogoods, find_nogood(&decision)).WillByDefault(Return(nullptr));
    EXPECT_FALSE(sut.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsTablingFailedAlternativesFinderTest, ATurnThroughTheRulesReadsNoTable) {
    ON_CALL(reads, find_table_read(&goal)).WillByDefault(Return(nullptr));
    EXPECT_EQ(sut.find_failed_alternatives(&decision),
              std::optional<pns_conflict_set>{pns_conflict_set::of({&earlier})});
}

TEST_F(PnsTablingFailedAlternativesFinderTest, TheRootGoalHasFailedExactlyWhenTheQueryIsComplete) {
    EXPECT_FALSE(sut.find_failed_alternatives(&task_node).has_value());
    ON_CALL(completion, is_complete(&root_goal)).WillByDefault(Return(true));
    EXPECT_EQ(sut.find_failed_alternatives(&task_node), std::optional<pns_conflict_set>{pns_conflict_set{}});
}
