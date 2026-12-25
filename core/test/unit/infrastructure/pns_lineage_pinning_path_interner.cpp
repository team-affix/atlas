#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "infrastructure/pns_lineage_pinning_path_interner.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockPinResolutionLineage {
    MOCK_METHOD(void, pin_resolution_lineage, (const resolution_lineage*), ());
};

struct MockInternPath {
    MOCK_METHOD(const pns_path*, intern_path, (const pns_path*, const resolution_lineage*), ());
};

struct PnsLineagePinningPathInternerTest : public ::testing::Test {
    StrictMock<MockPinResolutionLineage> pin;
    StrictMock<MockInternPath> intern;
    pns_lineage_pinning_path_interner<StrictMock<MockPinResolutionLineage>, StrictMock<MockInternPath>> interner{
        pin, intern};
    resolution_lineage rl{.parent = nullptr, .idx = 4};
    pns_path parent{.parent = nullptr, .resolution = nullptr, .depth = 0};
    pns_path child{.parent = &parent, .resolution = &rl, .depth = 1};
};

}

TEST_F(PnsLineagePinningPathInternerTest, TheResolutionIsPinnedThenItsNodeInterned) {
    InSequence order;
    EXPECT_CALL(pin, pin_resolution_lineage(&rl));
    EXPECT_CALL(intern, intern_path(&parent, &rl)).WillOnce(Return(&child));
    EXPECT_EQ(interner.intern_path(&parent, &rl), &child);
}
