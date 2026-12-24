#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_clash_recording_head_adder.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockTryAddHead {
    MOCK_METHOD(bool, try_add_head, (const resolution_lineage*, framed_expr, framed_expr));
};

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockAddClash {
    MOCK_METHOD(void, add_clash, (const goal_lineage*, pns_clash));
};

struct PnsClashRecordingHeadAdderTest : public ::testing::Test {
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage candidate{.parent = &goal, .idx = 3};
    framed_expr goal_fe{&goal_expr, 0};
    framed_expr head_fe{&head_expr, 8};
    PnsClashRecordingHeadAdderTest() {
        ON_CALL(current_path, current()).WillByDefault(Return(&node));
    }
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 3};
    NiceMock<MockTryAddHead> heads;
    NiceMock<MockGetCurrentPath> current_path;
    StrictMock<MockAddClash> clashes;
    pns_clash_recording_head_adder<NiceMock<MockTryAddHead>, NiceMock<MockGetCurrentPath>, StrictMock<MockAddClash>>
        adder{heads, current_path, clashes};
};

}

TEST_F(PnsClashRecordingHeadAdderTest, AHeadThatIsAddedRecordsNoClash) {
    ON_CALL(heads, try_add_head(&candidate, goal_fe, head_fe)).WillByDefault(Return(true));
    EXPECT_CALL(clashes, add_clash(_, _)).Times(0);
    EXPECT_TRUE(adder.try_add_head(&candidate, goal_fe, head_fe));
}

TEST_F(PnsClashRecordingHeadAdderTest, AHeadThatCannotBeAddedRecordsItsClashAndTheCurrentNodeAgainstItsGoal) {
    ON_CALL(heads, try_add_head(&candidate, goal_fe, head_fe)).WillByDefault(Return(false));
    const pns_clash clash{.unification = {.goal = goal_fe, .head = head_fe}, .node = &node};
    EXPECT_CALL(clashes, add_clash(&goal, clash));
    EXPECT_FALSE(adder.try_add_head(&candidate, goal_fe, head_fe));
}
