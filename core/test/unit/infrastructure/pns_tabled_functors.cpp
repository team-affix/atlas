#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_tabled_functors.hpp"

namespace {

struct PnsTabledFunctorsTest : public ::testing::Test {
    pns_tabled_functors functors{{2, 5}};
};

}

TEST_F(PnsTabledFunctorsTest, OnlyTheGivenFunctorsAreTabled) {
    EXPECT_TRUE(functors.is_tabled_functor(2));
    EXPECT_TRUE(functors.is_tabled_functor(5));
    EXPECT_FALSE(functors.is_tabled_functor(3));
}
