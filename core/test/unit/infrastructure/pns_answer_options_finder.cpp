#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_answer_options_finder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockFindTableRead {
    MOCK_METHOD(const pns_table_read*, find_table_read, (const goal_lineage*), (const));
};

struct MockGetAnswers {
    MOCK_METHOD(const std::vector<rule_id>&, get_answers, (const expr*), (const));
};

struct MockFindResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, find_resolution_lineage, (const goal_lineage*, rule_id), (const));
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

struct MockAddNogoodElimination {
    MOCK_METHOD(void, add_nogood_elimination, (const goal_lineage*, const pns_path*));
};

struct PnsAnswerOptionsFinderTest : public ::testing::Test {
    PnsAnswerOptionsFinderTest() {
        ON_CALL(reads, find_table_read(&goal)).WillByDefault(Return(&read));
        ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(found));
        ON_CALL(cursor, current()).WillByDefault(Return(&node));
        ON_CALL(lineages, make_resolution_lineage(&goal, 5)).WillByDefault(Return(&answer_5));
        ON_CALL(lineages, make_resolution_lineage(&goal, 6)).WillByDefault(Return(&answer_6));
        ON_CALL(lineages, make_resolution_lineage(&goal, 7)).WillByDefault(Return(&answer_7));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    expr call{expr::functor{.id = 1, .args = {}}};
    pns_table_read read{.call = &call, .answer_count = 3};
    std::vector<rule_id> found{5, 6, 7};
    resolution_lineage answer_5{.parent = &goal, .idx = 5};
    resolution_lineage answer_6{.parent = &goal, .idx = 6};
    resolution_lineage answer_7{.parent = &goal, .idx = 7};
    pns_conflict_set reasons;

    NiceMock<MockFindTableRead> reads;
    NiceMock<MockGetAnswers> answers;
    NiceMock<MockFindResolutionLineage> made_lineages;
    NiceMock<MockMakeResolutionLineage> lineages;
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindPath> paths;
    NiceMock<MockFindNogood> nogoods;
    StrictMock<MockAddNogoodElimination> eliminations;
    pns_answer_options_finder<NiceMock<MockFindTableRead>, NiceMock<MockGetAnswers>,
                              NiceMock<MockFindResolutionLineage>, NiceMock<MockMakeResolutionLineage>,
                              NiceMock<MockGetCurrentPath>, NiceMock<MockFindPath>, NiceMock<MockFindNogood>,
                              StrictMock<MockAddNogoodElimination>>
        sut{reads, answers, made_lineages, lineages, cursor, paths, nogoods, eliminations};
};

}

TEST_F(PnsAnswerOptionsFinderTest, EveryAnswerNotYetTriedIsAnOption) {
    EXPECT_THAT(sut.find_options(&goal), ElementsAre(&answer_5, &answer_6, &answer_7));
}

TEST_F(PnsAnswerOptionsFinderTest, AnAnswerWhosePathIsANogoodIsRecordedAndLeftOut) {
    ON_CALL(made_lineages, find_resolution_lineage(&goal, 6)).WillByDefault(Return(&answer_6));
    ON_CALL(paths, find_path(&node, &answer_6)).WillByDefault(Return(&other_node));
    ON_CALL(nogoods, find_nogood(&other_node)).WillByDefault(Return(&reasons));
    EXPECT_CALL(eliminations, add_nogood_elimination(&goal, &other_node));
    EXPECT_THAT(sut.find_options(&goal), ElementsAre(&answer_5, &answer_7));
}

TEST_F(PnsAnswerOptionsFinderTest, AnAnswerTriedBeforeWithoutANogoodIsStillAnOption) {
    ON_CALL(made_lineages, find_resolution_lineage(&goal, 6)).WillByDefault(Return(&answer_6));
    ON_CALL(paths, find_path(&node, &answer_6)).WillByDefault(Return(&other_node));
    EXPECT_THAT(sut.find_options(&goal), ElementsAre(&answer_5, &answer_6, &answer_7));
}
