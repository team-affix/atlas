#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_unification_recording_node_recorder.hpp"
#include "value_objects/expr.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindResolutionUnification {
    MOCK_METHOD(pns_resolution_unification, find_resolution_unification, (const resolution_lineage*), (const));
};

struct MockRecordUnification {
    MOCK_METHOD(void, record_unification, (const pns_path*, pns_resolution_unification));
};

struct MockRecordNode {
    MOCK_METHOD(void, record_node, (const resolution_lineage*, const pns_path*));
};

struct PnsUnificationRecordingNodeRecorderTest : public ::testing::Test {
    PnsUnificationRecordingNodeRecorderTest() {
        ON_CALL(finder, find_resolution_unification(&candidate)).WillByDefault(Return(unification));
    }
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_resolution_unification unification{.goal = {&goal_expr, 0}, .head = {&head_expr, 12}};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    pns_path node{.parent = nullptr, .resolution = &candidate, .depth = 1};
    NiceMock<MockFindResolutionUnification> finder;
    StrictMock<MockRecordUnification> unifications;
    StrictMock<MockRecordNode> nodes;
    pns_unification_recording_node_recorder<NiceMock<MockFindResolutionUnification>,
                                            StrictMock<MockRecordUnification>, StrictMock<MockRecordNode>>
        recorder{finder, unifications, nodes};
};

}

TEST_F(PnsUnificationRecordingNodeRecorderTest, TheResolutionsUnificationIsRecordedAgainstTheNodeThenTheNodeIsRecorded) {
    InSequence order;
    EXPECT_CALL(unifications, record_unification(&node, unification));
    EXPECT_CALL(nodes, record_node(&candidate, &node));
    recorder.record_node(&candidate, &node);
}
