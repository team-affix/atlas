#ifndef PNS_FRONTIER_BUDGET_HPP
#define PNS_FRONTIER_BUDGET_HPP

#include <cstddef>
#include "debug_assert.hpp"

// Counts the resolutions an episode makes past the interned frontier against its budget of k.
struct pns_frontier_budget {
    pns_frontier_budget(size_t budget);
    void reset();
    void spend();
    bool is_spent() const;

private:
    size_t budget_;
    size_t spent_;
};

#endif
