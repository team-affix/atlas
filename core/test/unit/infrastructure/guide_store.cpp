#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_store.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct GuideStoreTest : public ::testing::Test {
    expr goal_a{expr::functor{1, {}}};
    expr goal_b{expr::functor{2, {}}};
    guide first{.goal = &goal_b, .companions = {}, .guard = {}, .var_count = 0};
    guide second{.goal = &goal_a, .companions = {&goal_b}, .guard = {}, .var_count = 3};
    guide_store stored;
};

}

TEST_F(GuideStoreTest, ThereAreNoneAtFirst) {
    EXPECT_THAT(stored.list_guides(), IsEmpty());
}

TEST_F(GuideStoreTest, TheyAreListedInTheOrderTheyWerePushed) {
    stored.push(first);
    stored.push(second);
    EXPECT_THAT(stored.list_guides(), ElementsAre(first, second));
}
