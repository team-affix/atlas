#include <stdexcept>
#include <unordered_set>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_shared_degree_finder.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

using key_set_t = std::unordered_set<uint32_t>;

struct MockFindRepresentatives {
    MOCK_METHOD(const key_set_t*, find_representatives, (const goal_lineage*), (const));
};

struct MockCountGoalsHolding {
    MOCK_METHOD(size_t, count_goals_holding, (uint32_t), (const));
};

struct PnsSharedDegreeFinderTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    key_set_t two_representatives{10, 11};
    NiceMock<MockFindRepresentatives> representatives;
    NiceMock<MockCountGoalsHolding> holders;
    pns_shared_degree_finder<NiceMock<MockFindRepresentatives>, NiceMock<MockCountGoalsHolding>>
        finder{representatives, holders};
};

}

TEST_F(PnsSharedDegreeFinderTest, AGoalHoldingNoRepresentativesHasDegreeZero) {
    ON_CALL(representatives, find_representatives(&goal)).WillByDefault(Return(nullptr));
    EXPECT_EQ(finder.find_shared_degree(&goal), 0u);
}

TEST_F(PnsSharedDegreeFinderTest, EachRepresentativeAddsTheOtherGoalsHoldingIt) {
    ON_CALL(representatives, find_representatives(&goal)).WillByDefault(Return(&two_representatives));
    ON_CALL(holders, count_goals_holding(10)).WillByDefault(Return(3u));
    ON_CALL(holders, count_goals_holding(11)).WillByDefault(Return(1u));
    EXPECT_EQ(finder.find_shared_degree(&goal), 2u);
}

TEST_F(PnsSharedDegreeFinderTest, AGoalSharingTwoRepresentativesWithOneOtherCountsItTwice) {
    ON_CALL(representatives, find_representatives(&goal)).WillByDefault(Return(&two_representatives));
    ON_CALL(holders, count_goals_holding(10)).WillByDefault(Return(2u));
    ON_CALL(holders, count_goals_holding(11)).WillByDefault(Return(2u));
    EXPECT_EQ(finder.find_shared_degree(&goal), 2u);
}

TEST_F(PnsSharedDegreeFinderTest, ARepresentativeNoGoalHoldsBreaksTheInvariant) {
    ON_CALL(representatives, find_representatives(&goal)).WillByDefault(Return(&two_representatives));
    ON_CALL(holders, count_goals_holding(10)).WillByDefault(Return(0u));
    ON_CALL(holders, count_goals_holding(11)).WillByDefault(Return(1u));
    EXPECT_THROW(finder.find_shared_degree(&goal), std::logic_error);
}
