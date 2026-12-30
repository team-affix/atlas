#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_current_task_finder.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct PnsCurrentTaskFinderTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};

    NiceMock<MockGetCurrentPath> cursor;
    pns_current_task_finder<NiceMock<MockGetCurrentPath>>
        sut{cursor};
};

}

TEST_F(PnsCurrentTaskFinderTest, TheTaskIsPickedAtThePathsFirstStep) {
    ON_CALL(cursor, current()).WillByDefault(Return(&other_node));
    EXPECT_EQ(sut.find_task_node(), &node);
    ON_CALL(cursor, current()).WillByDefault(Return(&node));
    EXPECT_EQ(sut.find_task_node(), &node);
}
