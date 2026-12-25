#ifndef DBUCT_PNS_TRIM_TOTALS_HPP
#define DBUCT_PNS_TRIM_TOTALS_HPP

#include <compare>
#include <cstddef>

// What trimming has done over a run: how many nogoods were trimmed below, and how many path nodes and DBUCT tree nodes
// were erased below them.
struct dbuct_pns_trim_totals {
    size_t nogoods;
    size_t path_nodes;
    size_t tree_nodes;
    auto operator<=>(const dbuct_pns_trim_totals&) const = default;
};

#endif
