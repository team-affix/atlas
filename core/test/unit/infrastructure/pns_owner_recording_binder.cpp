#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_owner_recording_binder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockRecordBindingOwner {
    MOCK_METHOD(void, record_owner, (uint32_t, const pns_path*));
};

struct MockBindSharedVar {
    MOCK_METHOD(void, bind, (uint32_t, framed_expr));
};

struct PnsOwnerRecordingBinderTest : public ::testing::Test {
    expr atom{expr::functor{1, {}}};
    pns_path node{.parent = nullptr, .resolution = nullptr};
    NiceMock<MockGetCurrentPath> current_path;
    StrictMock<MockRecordBindingOwner> owners;
    StrictMock<MockBindSharedVar> shared;
    pns_owner_recording_binder<NiceMock<MockGetCurrentPath>, StrictMock<MockRecordBindingOwner>,
                               StrictMock<MockBindSharedVar>>
        binder{current_path, owners, shared};
};

}

TEST_F(PnsOwnerRecordingBinderTest, TheCurrentPathNodeIsRecordedAsOwnerThenTheBindingIsMade) {
    const framed_expr value{&atom, 3};
    ON_CALL(current_path, current()).WillByDefault(Return(&node));
    InSequence order;
    EXPECT_CALL(owners, record_owner(5u, &node));
    EXPECT_CALL(shared, bind(5u, value));
    binder.bind(5, value);
}
