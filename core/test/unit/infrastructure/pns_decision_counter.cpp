#include <gtest/gtest.h>
#include "infrastructure/pns_decision_counter.hpp"

namespace {

struct PnsDecisionCounterTest : public ::testing::Test {
    pns_decision_counter counter{};
};

}

TEST_F(PnsDecisionCounterTest, ACounterStartsAtZero) {
    EXPECT_EQ(counter.count(), 0u);
}

TEST_F(PnsDecisionCounterTest, IncrementingAddsOne) {
    counter.increment();
    counter.increment();
    EXPECT_EQ(counter.count(), 2u);
}

TEST_F(PnsDecisionCounterTest, PoppingAFrameRestoresTheCountItWasPushedWith) {
    counter.increment();
    counter.push_frame();
    counter.increment();
    counter.increment();
    counter.pop_frame();
    EXPECT_EQ(counter.count(), 1u);
}

TEST_F(PnsDecisionCounterTest, PoppingWithoutAPushedFrameBreaksTheInvariant) {
    EXPECT_THROW(counter.pop_frame(), std::logic_error);
}
