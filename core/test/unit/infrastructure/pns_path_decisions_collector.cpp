#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_path_decisions_collector.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

// The path is: decision, propagation, forced turn, decision.
struct PnsPathDecisionsCollectorTest : public ::testing::Test {
    PnsPathDecisionsCollectorTest() {
        ON_CALL(turns, find_turn(_)).WillByDefault(Return(nullptr));
        ON_CALL(turns, find_turn(&first)).WillByDefault(Return(&decision_turn));
        ON_CALL(turns, find_turn(&forced)).WillByDefault(Return(&forced_turn));
        ON_CALL(turns, find_turn(&last)).WillByDefault(Return(&decision_turn));
    }
    resolution_lineage option_a{.parent = nullptr, .idx = 0};
    resolution_lineage option_b{.parent = nullptr, .idx = 1};
    pns_path first{.parent = nullptr, .resolution = &option_a};
    pns_path propagation{.parent = &first, .resolution = &option_a};
    pns_path forced{.parent = &propagation, .resolution = &option_a};
    pns_path last{.parent = &forced, .resolution = &option_b};
    pns_turn_record decision_turn{.options = {&option_a, &option_b}, .turn_count = 1, .decision_count = 1};
    pns_turn_record forced_turn{.options = {&option_a}, .turn_count = 2, .decision_count = 1};
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindTurn> turns;
    pns_path_decisions_collector<NiceMock<MockGetCurrentPath>, NiceMock<MockFindTurn>> collector{cursor, turns};
};

}

TEST_F(PnsPathDecisionsCollectorTest, OnlyTheDecisionsOfThePathAreCollected) {
    ON_CALL(cursor, current()).WillByDefault(Return(&last));
    EXPECT_EQ(collector.collect_decisions().decisions, pns_conflict_set::of({&first, &last}).decisions);
}

TEST_F(PnsPathDecisionsCollectorTest, TheRootPathHasNoDecisions) {
    ON_CALL(cursor, current()).WillByDefault(Return(nullptr));
    EXPECT_TRUE(collector.collect_decisions().decisions.empty());
}
