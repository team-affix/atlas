#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_path_resolutions_collector.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct PnsPathResolutionsCollectorTest : public ::testing::Test {
    resolution_lineage option_a{.parent = nullptr, .idx = 0};
    resolution_lineage option_b{.parent = nullptr, .idx = 1};
    pns_path first{.parent = nullptr, .resolution = &option_a, .depth = 1};
    pns_path second{.parent = &first, .resolution = &option_b, .depth = 2};
    NiceMock<MockGetCurrentPath> cursor;
    pns_path_resolutions_collector<NiceMock<MockGetCurrentPath>> collector{cursor};
};

}

TEST_F(PnsPathResolutionsCollectorTest, EveryResolutionOfThePathIsCollected) {
    ON_CALL(cursor, current()).WillByDefault(Return(&second));
    EXPECT_EQ(collector.collect_resolutions(),
              (std::unordered_set<const resolution_lineage*>{&option_a, &option_b}));
}

TEST_F(PnsPathResolutionsCollectorTest, TheRootPathHasNoResolutions) {
    ON_CALL(cursor, current()).WillByDefault(Return(nullptr));
    EXPECT_TRUE(collector.collect_resolutions().empty());
}
