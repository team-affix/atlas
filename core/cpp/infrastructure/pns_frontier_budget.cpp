#include "infrastructure/pns_frontier_budget.hpp"

pns_frontier_budget::pns_frontier_budget(size_t budget)
    : budget_(budget)
    , spent_(0) {}

void pns_frontier_budget::reset() {
    spent_ = 0;
}

void pns_frontier_budget::spend() {
    DEBUG_ASSERT(spent_ < budget_);
    ++spent_;
}

bool pns_frontier_budget::is_spent() const {
    return spent_ >= budget_;
}
