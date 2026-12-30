#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guides.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct GuidesTest : public ::testing::Test {
    expr goal_a{expr::functor{1, {}}};
    expr goal_b{expr::functor{2, {}}};
    guide first{.goal = &goal_b, .companions = {}, .var_count = 0};
    guide second{.goal = &goal_a, .companions = {&goal_b}, .var_count = 3};
    guides stored;
};

}

TEST_F(GuidesTest, ThereAreNoneAtFirst) {
    EXPECT_THAT(stored.list_guides(), IsEmpty());
}

TEST_F(GuidesTest, TheyAreListedInTheOrderTheyWerePushed) {
    stored.push(first);
    stored.push(second);
    EXPECT_THAT(stored.list_guides(), ElementsAre(first, second));
}
