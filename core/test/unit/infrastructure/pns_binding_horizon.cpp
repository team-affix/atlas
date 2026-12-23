#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_binding_horizon.hpp"
#include "value_objects/expr.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindBinding {
    MOCK_METHOD(const framed_expr*, find, (uint32_t), (const));
};

struct MockFindBindingOwner {
    MOCK_METHOD(const pns_path*, find_owner, (uint32_t), (const));
};

// The current path is shallow -> deep.
struct PnsBindingHorizonTest : public ::testing::Test {
    PnsBindingHorizonTest() {
        ON_CALL(bindings, find(4)).WillByDefault(Return(&bound));
        ON_CALL(bindings, find(5)).WillByDefault(Return(nullptr));
        ON_CALL(owners, find_owner(4)).WillByDefault(Return(&deep));
    }
    expr atom{expr::functor{1, {}}};
    framed_expr bound{&atom, 0};
    pns_path shallow{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path deep{.parent = &shallow, .resolution = nullptr, .depth = 2};
    NiceMock<MockFindBinding> bindings;
    NiceMock<MockFindBindingOwner> owners;
    pns_binding_horizon<NiceMock<MockFindBinding>, NiceMock<MockFindBindingOwner>> horizon{bindings, owners};
};

}

TEST_F(PnsBindingHorizonTest, ABindingOwnedAtTheHorizonIsFound) {
    horizon.set_horizon(&deep);
    EXPECT_EQ(horizon.find(4), &bound);
}

TEST_F(PnsBindingHorizonTest, ABindingOwnedBeyondTheHorizonIsNotFound) {
    horizon.set_horizon(&shallow);
    EXPECT_EQ(horizon.find(4), nullptr);
}

TEST_F(PnsBindingHorizonTest, AtTheRootNoBindingIsFound) {
    horizon.set_horizon(nullptr);
    EXPECT_EQ(horizon.find(4), nullptr);
}

TEST_F(PnsBindingHorizonTest, AnUnboundKeyIsNotFound) {
    horizon.set_horizon(&deep);
    EXPECT_EQ(horizon.find(5), nullptr);
}

TEST_F(PnsBindingHorizonTest, ABindingWithoutAnOwnerBreaksTheInvariant) {
    ON_CALL(owners, find_owner(4)).WillByDefault(Return(nullptr));
    horizon.set_horizon(&deep);
    EXPECT_THROW(horizon.find(4), std::logic_error);
}
