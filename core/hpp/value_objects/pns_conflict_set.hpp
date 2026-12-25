#ifndef PNS_CONFLICT_SET_HPP
#define PNS_CONFLICT_SET_HPP

#include <compare>
#include <vector>
#include "value_objects/pns_path.hpp"

// The decisions a conflict depends on, each named by the path node where it was made. They are kept sorted by
// address with no repeats, so two sets with the same decisions compare equal; build one with of() from decisions in
// any order.
struct pns_conflict_set {
    std::vector<const pns_path*> decisions;
    static pns_conflict_set of(std::vector<const pns_path*> decisions);
    auto operator<=>(const pns_conflict_set&) const = default;
};

#endif
