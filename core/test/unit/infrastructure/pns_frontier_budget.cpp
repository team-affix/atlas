#include <gtest/gtest.h>
#include "infrastructure/pns_frontier_budget.hpp"

namespace {

struct PnsFrontierBudgetTest : public ::testing::Test {
    pns_frontier_budget budget{2};
};

}

TEST_F(PnsFrontierBudgetTest, AFreshBudgetIsNotSpent) {
    EXPECT_FALSE(budget.is_spent());
}

TEST_F(PnsFrontierBudgetTest, SpendingKTimesSpendsIt) {
    budget.spend();
    EXPECT_FALSE(budget.is_spent());
    budget.spend();
    EXPECT_TRUE(budget.is_spent());
}

TEST_F(PnsFrontierBudgetTest, ResettingRefillsIt) {
    budget.spend();
    budget.spend();
    budget.reset();
    EXPECT_FALSE(budget.is_spent());
}

TEST_F(PnsFrontierBudgetTest, SpendingASpentBudgetBreaksTheInvariant) {
    budget.spend();
    budget.spend();
    EXPECT_THROW(budget.spend(), std::logic_error);
}
