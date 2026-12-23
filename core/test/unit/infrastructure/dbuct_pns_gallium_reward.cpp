#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_gallium_reward.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct DbuctPnsGalliumRewardTest : public ::testing::Test {
    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 9};
    pns_path termination{.parent = &nogood, .resolution = nullptr, .depth = 14};
    NiceMock<MockGetCurrentPath> paths;
    dbuct_pns_gallium_reward<NiceMock<MockGetCurrentPath>> reward{paths};
};

}

TEST_F(DbuctPnsGalliumRewardTest, AConflictEarnsMinusTheDepthOfThePathItEndedOnNotOfItsNogood) {
    ON_CALL(paths, current()).WillByDefault(Return(&termination));
    EXPECT_EQ(reward.conflict_reward(&nogood), -14.0);
}

TEST_F(DbuctPnsGalliumRewardTest, ASolutionEarnsNothing) {
    ON_CALL(paths, current()).WillByDefault(Return(&termination));
    EXPECT_EQ(reward.solution_reward(), 0.0);
}

TEST_F(DbuctPnsGalliumRewardTest, AnExhaustedEpisodeEarnsMinusTheDepthOfThePathItEndedOn) {
    ON_CALL(paths, current()).WillByDefault(Return(&termination));
    EXPECT_EQ(reward.exhaustion_reward(), -14.0);
}

TEST_F(DbuctPnsGalliumRewardTest, AnEpisodeEndedAtTheRootEarnsNothing) {
    ON_CALL(paths, current()).WillByDefault(Return(nullptr));
    EXPECT_EQ(reward.exhaustion_reward(), 0.0);
}
