#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_clash_recording_router.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_resolution_unification.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindResolutionUnification {
    MOCK_METHOD(pns_resolution_unification, find_resolution_unification, (const resolution_lineage*), (const));
};

struct MockRoute {
    MOCK_METHOD(elimination_result, route, (const resolution_lineage*));
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockAddClash {
    MOCK_METHOD(void, add_clash, (const goal_lineage*, pns_clash));
};

struct PnsClashRecordingRouterTest : public ::testing::Test {
    PnsClashRecordingRouterTest() {
        ON_CALL(unifications, find_resolution_unification(&candidate)).WillByDefault(Return(unification));
        ON_CALL(current_path, current()).WillByDefault(Return(&node));
    }
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_resolution_unification unification{.goal = {&goal_expr, 0}, .head = {&head_expr, 12}};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    pns_path node{.parent = nullptr, .resolution = &candidate, .depth = 1};
    NiceMock<MockFindResolutionUnification> unifications;
    StrictMock<MockRoute> router;
    NiceMock<MockGetCurrentPath> current_path;
    StrictMock<MockAddClash> clashes;
    pns_clash_recording_router<NiceMock<MockFindResolutionUnification>, StrictMock<MockRoute>,
                               NiceMock<MockGetCurrentPath>, StrictMock<MockAddClash>>
        recording_router{unifications, router, current_path, clashes};
};

}

TEST_F(PnsClashRecordingRouterTest, AnEliminatedCandidateIsRoutedAndItsUnificationAndTheCurrentNodeAreRecordedAsAClash) {
    InSequence order;
    EXPECT_CALL(unifications, find_resolution_unification(&candidate)).WillOnce(Return(unification));
    EXPECT_CALL(router, route(&candidate)).WillOnce(Return(elimination_result::eliminated));
    EXPECT_CALL(clashes, add_clash(&goal, (pns_clash{.unification = unification, .node = &node})));
    EXPECT_EQ(recording_router.route(&candidate), elimination_result::eliminated);
}

TEST_F(PnsClashRecordingRouterTest, ARouteThatDoesNotEliminateBreaksTheInvariant) {
    EXPECT_CALL(router, route(&candidate)).WillOnce(Return(elimination_result::added_to_backlog));
    EXPECT_THROW(recording_router.route(&candidate), std::logic_error);
}
