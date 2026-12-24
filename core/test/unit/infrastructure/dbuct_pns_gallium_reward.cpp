#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_gallium_reward.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockGetDecisionCount {
    MOCK_METHOD(size_t, count, (), (const));
};

struct DbuctPnsGalliumRewardTest : public ::testing::Test {
    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 9};
    pns_turn_record nogood_turn{.options = {}, .turn_count = 7, .decision_count = 5};
    NiceMock<MockFindTurn> turns;
    NiceMock<MockGetDecisionCount> decisions;
    dbuct_pns_gallium_reward<NiceMock<MockFindTurn>, NiceMock<MockGetDecisionCount>> reward{turns, decisions};
};

}

TEST_F(DbuctPnsGalliumRewardTest, AConflictEarnsMinusTheDecisionsThroughTheLearnedNogood) {
    ON_CALL(turns, find_turn(&nogood)).WillByDefault(Return(&nogood_turn));
    EXPECT_EQ(reward.conflict_reward(&nogood), -5.0);
}

TEST_F(DbuctPnsGalliumRewardTest, ASolutionEarnsNothing) {
    EXPECT_EQ(reward.solution_reward(), 0.0);
}

TEST_F(DbuctPnsGalliumRewardTest, AnExhaustedEpisodeEarnsMinusTheDecisionsOnItsPath) {
    ON_CALL(decisions, count()).WillByDefault(Return(4));
    EXPECT_EQ(reward.exhaustion_reward(), -4.0);
}

TEST_F(DbuctPnsGalliumRewardTest, ANogoodThatIsNoTurnBreaksTheInvariant) {
    ON_CALL(turns, find_turn(&nogood)).WillByDefault(Return(nullptr));
    EXPECT_THROW(reward.conflict_reward(&nogood), std::logic_error);
}
