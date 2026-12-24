#ifndef PNS_CONFLICT_SET_HPP
#define PNS_CONFLICT_SET_HPP

#include <compare>
#include <set>
#include "value_objects/pns_path.hpp"

// The decisions a conflict depends on, each named by the path node where it was made.
struct pns_conflict_set {
    std::set<const pns_path*> decisions;
    auto operator<=>(const pns_conflict_set&) const = default;
};

#endif
