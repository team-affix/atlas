#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_nogood_learner.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockInsertNogood {
    MOCK_METHOD(void, insert_nogood, (const pns_path*, pns_conflict_set));
};

struct MockFindFailedAlternatives {
    MOCK_METHOD(std::optional<pns_conflict_set>, find_failed_alternatives, (const pns_path*));
};

struct MockFindConflictSet {
    MOCK_METHOD(pns_conflict_set, find_conflict_set, (const goal_lineage*));
};

// Decisions first, second and third are taken in that order on one path.
struct PnsNogoodLearnerTest : public ::testing::Test {
    PnsNogoodLearnerTest() {
        ON_CALL(turns, find_turn(&first)).WillByDefault(Return(&first_turn));
        ON_CALL(turns, find_turn(&second)).WillByDefault(Return(&second_turn));
        ON_CALL(turns, find_turn(&third)).WillByDefault(Return(&third_turn));
        ON_CALL(alternatives, find_failed_alternatives(_)).WillByDefault(Return(std::nullopt));
        ON_CALL(goal_reasons, find_conflict_set(_)).WillByDefault(Return(pns_conflict_set{}));
    }

    goal_lineage first_goal{.parent = nullptr, .idx = 0};
    goal_lineage second_goal{.parent = nullptr, .idx = 1};
    goal_lineage third_goal{.parent = nullptr, .idx = 2};
    resolution_lineage first_rl{.parent = &first_goal, .idx = 0};
    resolution_lineage second_rl{.parent = &second_goal, .idx = 0};
    resolution_lineage third_rl{.parent = &third_goal, .idx = 0};
    pns_path first{.parent = nullptr, .resolution = &first_rl};
    pns_path second{.parent = &first, .resolution = &second_rl};
    pns_path third{.parent = &second, .resolution = &third_rl};
    pns_turn_record first_turn{.options = {}, .turn_count = 1, .decision_count = 1};
    pns_turn_record second_turn{.options = {}, .turn_count = 2, .decision_count = 2};
    pns_turn_record third_turn{.options = {}, .turn_count = 3, .decision_count = 3};

    NiceMock<MockFindTurn> turns;
    StrictMock<MockInsertNogood> store;
    NiceMock<MockFindFailedAlternatives> alternatives;
    NiceMock<MockFindConflictSet> goal_reasons;
    pns_nogood_learner<NiceMock<MockFindTurn>, StrictMock<MockInsertNogood>, NiceMock<MockFindFailedAlternatives>,
                       NiceMock<MockFindConflictSet>>
        learner{turns, store, alternatives, goal_reasons};
};

}

TEST_F(PnsNogoodLearnerTest, AnEmptyConflictSetRefutesWithoutLearning) {
    EXPECT_FALSE(learner.learn(pns_conflict_set{}).has_value());
}

TEST_F(PnsNogoodLearnerTest, TheNewestDecisionIsLearnedWithTheSetAndRetractedWhileItHasAnOpenOption) {
    const pns_conflict_set conflict_set{.decisions = {&first, &third}};
    EXPECT_CALL(store, insert_nogood(&third, conflict_set));
    EXPECT_EQ(learner.learn(conflict_set), std::optional<const pns_path*>{&third});
}

TEST_F(PnsNogoodLearnerTest, WhenEveryOptionFailedTheSetsMergeAndTheNextNewestDecisionIsLearned) {
    ON_CALL(alternatives, find_failed_alternatives(&third))
        .WillByDefault(Return(pns_conflict_set{.decisions = {&second}}));
    ON_CALL(goal_reasons, find_conflict_set(&third_goal))
        .WillByDefault(Return(pns_conflict_set{.decisions = {&first}}));
    InSequence order;
    EXPECT_CALL(store, insert_nogood(&third, (pns_conflict_set{.decisions = {&third}})));
    EXPECT_CALL(store, insert_nogood(&second, (pns_conflict_set{.decisions = {&first, &second}})));
    EXPECT_EQ(learner.learn(pns_conflict_set{.decisions = {&third}}), std::optional<const pns_path*>{&second});
}

TEST_F(PnsNogoodLearnerTest, MergingDownToNoDecisionRefutes) {
    ON_CALL(alternatives, find_failed_alternatives(&first)).WillByDefault(Return(pns_conflict_set{}));
    EXPECT_CALL(store, insert_nogood(&first, (pns_conflict_set{.decisions = {&first}})));
    EXPECT_FALSE(learner.learn(pns_conflict_set{.decisions = {&first}}).has_value());
}
