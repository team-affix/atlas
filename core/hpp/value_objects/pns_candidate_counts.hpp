#ifndef PNS_CANDIDATE_COUNTS_HPP
#define PNS_CANDIDATE_COUNTS_HPP

#include <compare>
#include <cstddef>

// A goal's candidates: how many it had, and how many of them head unification has not eliminated.
struct pns_candidate_counts {
    size_t candidates;
    size_t survivors;
    auto operator<=>(const pns_candidate_counts&) const = default;
};

#endif
