#include <gtest/gtest.h>
#include "infrastructure/pns_untrimmed_nogoods.hpp"

namespace {

struct PnsUntrimmedNogoodsTest : public ::testing::Test {
    pns_path older{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path newer{.parent = &older, .resolution = nullptr, .depth = 2};
    pns_untrimmed_nogoods untrimmed{};
};

}

TEST_F(PnsUntrimmedNogoodsTest, NothingPushedPopsNothing) {
    EXPECT_FALSE(untrimmed.pop_untrimmed().has_value());
}

TEST_F(PnsUntrimmedNogoodsTest, PushedNogoodsPopNewestFirstAndOnce) {
    untrimmed.push_untrimmed(&older);
    untrimmed.push_untrimmed(&newer);
    EXPECT_EQ(untrimmed.pop_untrimmed(), std::optional<const pns_path*>(&newer));
    EXPECT_EQ(untrimmed.pop_untrimmed(), std::optional<const pns_path*>(&older));
    EXPECT_FALSE(untrimmed.pop_untrimmed().has_value());
}
