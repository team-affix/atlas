#include <gtest/gtest.h>
#include "infrastructure/pns_binding_owners.hpp"

namespace {

struct PnsBindingOwnersTest : public ::testing::Test {
    pns_path first{.parent = nullptr, .resolution = nullptr};
    pns_path second{.parent = &first, .resolution = nullptr};
    pns_binding_owners owners{};
};

}

TEST_F(PnsBindingOwnersTest, ARecordedOwnerIsFound) {
    owners.record_owner(7, &second);
    EXPECT_EQ(owners.find_owner(7), &second);
}

TEST_F(PnsBindingOwnersTest, PoppingAFrameForgetsTheOwnersRecordedSinceItWasPushed) {
    owners.record_owner(7, &first);
    owners.push_frame();
    owners.record_owner(8, &second);
    owners.pop_frame();
    EXPECT_EQ(owners.find_owner(7), &first);
    EXPECT_THROW(owners.find_owner(8), std::out_of_range);
}

TEST_F(PnsBindingOwnersTest, RecordingAKeyTwiceBreaksTheInvariant) {
    owners.record_owner(7, &first);
    EXPECT_THROW(owners.record_owner(7, &second), std::logic_error);
}
