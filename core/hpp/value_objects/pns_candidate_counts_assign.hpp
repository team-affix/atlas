#ifndef PNS_CANDIDATE_COUNTS_ASSIGN_HPP
#define PNS_CANDIDATE_COUNTS_ASSIGN_HPP

#include <compare>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_candidate_counts.hpp"

// Undo entry: a goal's candidate counts as they were before a change; all zeroes means the goal had none.
struct pns_candidate_counts_assign {
    const goal_lineage* goal;
    pns_candidate_counts previous;
    auto operator<=>(const pns_candidate_counts_assign&) const = default;
};

#endif
