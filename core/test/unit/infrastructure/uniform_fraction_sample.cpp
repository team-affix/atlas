#include <random>
#include <gtest/gtest.h>
#include "infrastructure/uniform_fraction_sample.hpp"

namespace {

struct UniformFractionSampleTest : public ::testing::Test {
    static constexpr size_t k_sample_count = 4000;

    std::mt19937 engine{7};
    uniform_fraction_sample<std::mt19937> sampler{engine};
};

}

TEST_F(UniformFractionSampleTest, EverySampleIsAtLeastZeroAndBelowOne) {
    for (size_t sample = 0; sample < k_sample_count; ++sample) {
        const double fraction = sampler.sample_fraction();
        EXPECT_GE(fraction, 0.0);
        EXPECT_LT(fraction, 1.0);
    }
}

TEST_F(UniformFractionSampleTest, AboutAFifthOfTheSamplesFallBelowAFifth) {
    size_t below_count = 0;
    for (size_t sample = 0; sample < k_sample_count; ++sample) {
        if (sampler.sample_fraction() < 0.2)
            ++below_count;
    }
    EXPECT_GT(below_count, k_sample_count * 15 / 100);
    EXPECT_LT(below_count, k_sample_count * 25 / 100);
}

TEST_F(UniformFractionSampleTest, TheSameSeedGivesTheSameSamples) {
    std::mt19937 other_engine{7};
    uniform_fraction_sample<std::mt19937> other{other_engine};
    for (size_t sample = 0; sample < 16; ++sample)
        EXPECT_EQ(sampler.sample_fraction(), other.sample_fraction());
}
