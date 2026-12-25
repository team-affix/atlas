#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_cached_goal_chooser.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindGoalChoice {
    MOCK_METHOD(const pns_goal_choice*, find_goal_choice, (const pns_path*), (const));
};

struct MockChooseGoal {
    MOCK_METHOD(pns_goal_choice, choose_goal, ());
};

struct MockStoreGoalChoice {
    MOCK_METHOD(void, store_goal_choice, (const pns_path*, pns_goal_choice));
};

struct PnsCachedGoalChooserTest : public ::testing::Test {
    PnsCachedGoalChooserTest() {
        ON_CALL(cursor, current()).WillByDefault(Return(&node));
        ON_CALL(cache, find_goal_choice(&node)).WillByDefault(Return(nullptr));
        ON_CALL(inner, choose_goal()).WillByDefault(Return(fresh_choice));
    }

    goal_lineage unit_goal{.parent = nullptr, .idx = 0};
    goal_lineage turn_goal{.parent = nullptr, .idx = 1};
    resolution_lineage resolution{.parent = &turn_goal, .idx = 0};
    pns_path node{.parent = nullptr, .resolution = &resolution, .depth = 1};
    pns_goal_choice cached_choice{.goal = &unit_goal, .unit = true};
    pns_goal_choice fresh_choice{.goal = &turn_goal, .unit = false};

    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindGoalChoice> cache;
    NiceMock<MockChooseGoal> inner;
    StrictMock<MockStoreGoalChoice> store;
    pns_cached_goal_chooser<NiceMock<MockGetCurrentPath>, NiceMock<MockFindGoalChoice>, NiceMock<MockChooseGoal>,
                            StrictMock<MockStoreGoalChoice>>
        chooser{cursor, cache, inner, store};
};

}

TEST_F(PnsCachedGoalChooserTest, APathWithNoStoredChoiceHasTheInjectedChooserMakeItThenStoresIt) {
    InSequence order;
    EXPECT_CALL(cache, find_goal_choice(&node)).WillOnce(Return(nullptr));
    EXPECT_CALL(inner, choose_goal()).WillOnce(Return(fresh_choice));
    EXPECT_CALL(store, store_goal_choice(&node, fresh_choice));
    EXPECT_EQ(chooser.choose_goal(), fresh_choice);
}

TEST_F(PnsCachedGoalChooserTest, APathWithAStoredChoiceReturnsItWithoutChoosingAgain) {
    ON_CALL(cache, find_goal_choice(&node)).WillByDefault(Return(&cached_choice));
    EXPECT_CALL(inner, choose_goal()).Times(0);
    EXPECT_EQ(chooser.choose_goal(), cached_choice);
}

TEST_F(PnsCachedGoalChooserTest, TheRootPathIsLookedUpAndStoredLikeAnyOther) {
    ON_CALL(cursor, current()).WillByDefault(Return(nullptr));
    EXPECT_CALL(cache, find_goal_choice(nullptr)).WillOnce(Return(nullptr));
    EXPECT_CALL(store, store_goal_choice(nullptr, fresh_choice));
    EXPECT_EQ(chooser.choose_goal(), fresh_choice);
}
