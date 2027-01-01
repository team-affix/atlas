#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_solution_steps_collector.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"
#include "value_objects/pns_turn_record.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockGetNogoodEliminations {
    MOCK_METHOD(const std::vector<const pns_path*>&, get_nogood_eliminations, (const goal_lineage*), (const));
};

struct MockGetTableReads {
    MOCK_METHOD(const std::vector<pns_table_read>&, get_table_reads, (const pns_path*), (const));
};

struct PnsSolutionStepsCollectorTest : public ::testing::Test {
    PnsSolutionStepsCollectorTest() {
        ON_CALL(cursor, current()).WillByDefault(Return(&last));
        ON_CALL(eliminations, get_nogood_eliminations(&root_goal)).WillByDefault(ReturnRef(nothing_ruled_out));
        ON_CALL(eliminations, get_nogood_eliminations(&task_goal)).WillByDefault(ReturnRef(ruled_out));
        ON_CALL(nogood_reads, get_table_reads(&nogood)).WillByDefault(ReturnRef(reads));
        ON_CALL(turns, find_turn(&first)).WillByDefault(Return(&task_turn));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    resolution_lineage other_step{.parent = &task_goal, .idx = 2};
    pns_path first{.parent = nullptr, .resolution = &task, .depth = 1};
    pns_path last{.parent = &first, .resolution = &step, .depth = 2};
    pns_path nogood{.parent = &first, .resolution = &other_step, .depth = 2};
    std::vector<const pns_path*> ruled_out{&nogood};
    std::vector<const pns_path*> nothing_ruled_out;
    std::vector<pns_table_read> reads{{.call = &call, .answer_count = 1}};
    pns_turn_record task_turn{.options = {&task, &step}, .turn_count = 1, .decision_count = 1};
    std::vector<pns_table_read> no_reads;
    pns_turn_record forced{.options = {&step}, .turn_count = 2, .decision_count = 1};
    pns_turn_record decision{.options = {&step, &other_step}, .turn_count = 2, .decision_count = 2};

    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindTurn> turns;
    NiceMock<MockGetNogoodEliminations> eliminations;
    NiceMock<MockGetTableReads> nogood_reads;
    pns_solution_steps_collector<NiceMock<MockGetCurrentPath>, NiceMock<MockFindTurn>,
                                 NiceMock<MockGetNogoodEliminations>, NiceMock<MockGetTableReads>>
        sut{cursor, turns, eliminations, nogood_reads};
};

}

TEST_F(PnsSolutionStepsCollectorTest, EveryDecisionIsCollected) {
    ON_CALL(turns, find_turn(&last)).WillByDefault(Return(&decision));
    EXPECT_EQ(sut.collect_decisions(), pns_conflict_set::of({&first, &last}));
}

TEST_F(PnsSolutionStepsCollectorTest, ATurnForcedByANogoodThatRestsOnATableIsCollectedToo) {
    ON_CALL(turns, find_turn(&last)).WillByDefault(Return(&forced));
    EXPECT_EQ(sut.collect_decisions(), pns_conflict_set::of({&first, &last}));
}

TEST_F(PnsSolutionStepsCollectorTest, ATurnForcedForGoodIsNotCollected) {
    ON_CALL(turns, find_turn(&last)).WillByDefault(Return(&forced));
    ON_CALL(nogood_reads, get_table_reads(&nogood)).WillByDefault(ReturnRef(no_reads));
    EXPECT_EQ(sut.collect_decisions(), pns_conflict_set::of({&first}));
}

TEST_F(PnsSolutionStepsCollectorTest, AUnitGoalsStepIsNotCollected) {
    EXPECT_EQ(sut.collect_decisions(), pns_conflict_set::of({&first}));
}
