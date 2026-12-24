#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_base_read_recorder.hpp"
#include "value_objects/expr.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindBinding {
    MOCK_METHOD(const framed_expr*, find, (uint32_t), (const));
};

struct PnsBaseReadRecorderTest : public ::testing::Test {
    expr atom{expr::functor{1, {}}};
    framed_expr bound{&atom, 0};
    NiceMock<MockFindBinding> base;
    pns_base_read_recorder<NiceMock<MockFindBinding>> recorder{base};
};

}

TEST_F(PnsBaseReadRecorderTest, AFoundBindingIsReturnedAndItsKeyRecorded) {
    ON_CALL(base, find(4)).WillByDefault(Return(&bound));
    EXPECT_EQ(recorder.find(4), &bound);
    EXPECT_EQ(recorder.get_reads(), (std::vector<uint32_t>{4}));
}

TEST_F(PnsBaseReadRecorderTest, AnUnboundKeyIsNotRecorded) {
    ON_CALL(base, find(4)).WillByDefault(Return(nullptr));
    EXPECT_EQ(recorder.find(4), nullptr);
    EXPECT_TRUE(recorder.get_reads().empty());
}

TEST_F(PnsBaseReadRecorderTest, ClearingForgetsTheReads) {
    ON_CALL(base, find(4)).WillByDefault(Return(&bound));
    recorder.find(4);
    recorder.clear_reads();
    EXPECT_TRUE(recorder.get_reads().empty());
}
