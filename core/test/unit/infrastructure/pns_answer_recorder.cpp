#include <unordered_map>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_answer_recorder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_resolution_unification.hpp"
#include "value_objects/rule.hpp"

using ::testing::DoAll;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::SetArgReferee;
using ::testing::StrictMock;
using ::testing::_;

namespace {

struct MockFindTaskNode {
    MOCK_METHOD(const pns_path*, find_task_node, (), (const));
};

struct MockGetCall {
    MOCK_METHOD(const expr*, get_call, (rule_id), (const));
};

struct MockFindUnification {
    MOCK_METHOD(const pns_resolution_unification&, find_unification, (const pns_path*), (const));
};

struct MockNormalize {
    MOCK_METHOD(const expr*, normalize, (framed_expr, uint32_t, (std::unordered_map<uint32_t, uint32_t>&)));
};

struct MockIsKnownAnswer {
    MOCK_METHOD(bool, is_known_answer, (const expr*, const expr*), (const));
};

struct MockInsertKnownAnswer {
    MOCK_METHOD(void, insert_known_answer, (const expr*, const expr*));
};

struct MockPushRule {
    MOCK_METHOD(rule_id, push_rule, (rule));
};

struct MockInsertAnswer {
    MOCK_METHOD(void, insert_answer, (const expr*, rule_id));
};

struct PnsAnswerRecorderTest : public ::testing::Test {
    PnsAnswerRecorderTest() {
        ON_CALL(tasks, find_task_node()).WillByDefault(Return(&task_node));
        ON_CALL(calls, get_call(9)).WillByDefault(Return(&call));
        ON_CALL(unifications, find_unification(&task_node)).WillByDefault(ReturnRef(unification));
        ON_CALL(normalizer, normalize(framed_expr{&call, 30}, 0, _))
            .WillByDefault(DoAll(SetArgReferee<2>(renumbered), Return(&answer)));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path task_node{.parent = nullptr, .resolution = &task, .depth = 1};
    expr call{expr::functor{.id = 1, .args = {}}};
    expr answer{expr::functor{.id = 2, .args = {}}};
    expr root{expr::functor{.id = 0, .args = {}}};
    pns_resolution_unification unification{.goal = {&root, 0}, .head = {&root, 30}};
    std::unordered_map<uint32_t, uint32_t> renumbered{{30, 0}, {31, 1}};

    NiceMock<MockFindTaskNode> tasks;
    NiceMock<MockGetCall> calls;
    NiceMock<MockFindUnification> unifications;
    NiceMock<MockNormalize> normalizer;
    NiceMock<MockIsKnownAnswer> known;
    StrictMock<MockInsertKnownAnswer> known_inserts;
    StrictMock<MockPushRule> rules;
    StrictMock<MockInsertAnswer> answers;
    pns_answer_recorder<NiceMock<MockFindTaskNode>, NiceMock<MockGetCall>, NiceMock<MockFindUnification>,
                        NiceMock<MockNormalize>, NiceMock<MockIsKnownAnswer>, StrictMock<MockInsertKnownAnswer>,
                        StrictMock<MockPushRule>, StrictMock<MockInsertAnswer>>
        sut{tasks, calls, unifications, normalizer, known, known_inserts, rules, answers};
};

}

TEST_F(PnsAnswerRecorderTest, ANewAnswerBecomesAFactOfItsTable) {
    EXPECT_CALL(known_inserts, insert_known_answer(&call, &answer));
    EXPECT_CALL(rules, push_rule(rule{&answer, {}, 2})).WillOnce(Return(70));
    EXPECT_CALL(answers, insert_answer(&call, 70));
    sut.record_answer();
}

TEST_F(PnsAnswerRecorderTest, AnAnswerTheTableHasIsDropped) {
    ON_CALL(known, is_known_answer(&call, &answer)).WillByDefault(Return(true));
    sut.record_answer();
}
